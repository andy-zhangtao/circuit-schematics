/*
  人体存在感应灯（省电版）
  板子：NodeMCU ESP-32S，丝印 V1.1 / 101010，芯片 ESP-32S，Type-C。
  PlatformIO / Arduino 开发板选 “NodeMCU-32S”。若列表里没有，选 “ESP32 Dev Module”。

  接线都在有 3V3、GND、5V 的那一侧。
  丝印 P32 / GPIO32 -> ES2812 DIN（建议串联 470Ω，不串灯也能亮）
  丝印 P25 / GPIO25 -> 接 LD2420-P OT1/TX（ESP32 的 UART2 接收）
  丝印 P26 / GPIO26 -> 接 LD2420-P RX（ESP32 的 UART2 发送）
  丝印 P27 / GPIO27 -> 接 LD2420-P OT2（有人时为高）

  省电：空闲时 ESP32 deep sleep，每 3 秒醒来扫一次存在。
  夜间有人且允许亮灯时保持清醒，跑红@50% / 橙@75% / 白@100% 阶段；
  无人满 5 秒灭灯后回到 3 秒 deep-sleep 扫描。
  白天窗口（默认 07:00–18:00，按已设置的 Asia/Shanghai 壁钟）有人也不亮灯。
  无 Wi‑Fi；串口设时。掉电后 RTC 清零，需重新设时。未设时时白天门控不生效（仍可亮灯，方便演示）。

  当前接线雷达常供电。若要进一步省电，需另加 GPIO 开关雷达 VCC（本固件不改接线）。
*/

#include <Adafruit_NeoPixel.h>
#include <esp_sleep.h>
#include <time.h>
#include <sys/time.h>

static const uint8_t LED_PIN = 32;       // 丝印 P32
static const uint8_t RADAR_RX_PIN = 25;  // 丝印 P25，接雷达 OT1
static const uint8_t RADAR_TX_PIN = 26;  // 丝印 P26，接雷达 RX
static const uint8_t RADAR_OT2_PIN = 27; // 丝印 P27，接雷达 OT2
static const uint16_t LED_COUNT = 16;
static const uint32_t RADAR_BAUD = 115200;

// 8 位亮度：50%、75%、最大。255 * 0.50 = 127.5，取 128；255 * 0.75 = 191.25，取 191。
static const uint8_t BRIGHTNESS_50 = 128;
static const uint8_t BRIGHTNESS_75 = 191;
static const uint8_t BRIGHTNESS_MAX = 255;

// 满通道颜色。橙色取 (255, 128, 0)，在 WS2812 上偏橙，不是黄。
static const uint8_t COLOR_RED_R = 255;
static const uint8_t COLOR_RED_G = 0;
static const uint8_t COLOR_RED_B = 0;
static const uint8_t COLOR_ORANGE_R = 255;
static const uint8_t COLOR_ORANGE_G = 128;
static const uint8_t COLOR_ORANGE_B = 0;
static const uint8_t COLOR_WHITE_R = 255;
static const uint8_t COLOR_WHITE_G = 255;
static const uint8_t COLOR_WHITE_B = 255;

static const unsigned long MORE_THAN_5S_MS = 5000;
static const unsigned long MORE_THAN_10S_MS = 10000;
static const unsigned long LEAVE_OFF_MS = 5000;
// 串口超过这么久没有新的完整结果，才改用 OT2 的有人/无人电平。
static const unsigned long UART_STALE_MS = 1500;

// 空闲扫描：deep sleep 周期（秒）与每次醒来采样窗口。
static const uint64_t SLEEP_SCAN_US = 3ULL * 1000000ULL;
static const unsigned long SCAN_WINDOW_MS = 400;
// 冷启动后保持清醒一段时间，方便串口设时。
static const unsigned long COLD_BOOT_AWAKE_MS = 15000;

// 白天不亮灯窗口（本地壁钟，默认按 Asia/Shanghai 理解）。
static const int DAY_START_HOUR = 7;
static const int DAY_END_HOUR = 18;

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
HardwareSerial radarSerial(2);

enum PresenceSource : uint8_t {
  SOURCE_NONE = 0,
  SOURCE_UART = 1,
  SOURCE_OT2 = 2
};

bool radarPresent = false;
bool haveRadarReport = false;
PresenceSource lastSource = SOURCE_NONE;
unsigned long lastUartReportMs = 0;

bool sessionOn = false;
unsigned long presenceStartedMs = 0;
bool leaveTiming = false;
unsigned long leaveStartedMs = 0;

// 存活于 deep sleep，掉电清零：是否已通过串口设过壁钟。
RTC_DATA_ATTR bool wallClockSet = false;

struct LightStage {
  uint8_t brightness;
  uint8_t red;
  uint8_t green;
  uint8_t blue;
};

LightStage shownStage = {0, 0, 0, 0};

char lineBuf[48];
uint8_t lineLen = 0;

char hostLineBuf[64];
uint8_t hostLineLen = 0;

static const uint8_t FRAME_HEADER[4] = {0xF4, 0xF3, 0xF2, 0xF1};
uint8_t frameBuf[48];
uint8_t frameLen = 0;
uint8_t headerMatch = 0;
bool inFrame = false;
uint16_t frameNeed = 0;

bool stayAwake = false;
unsigned long coldBootDeadlineMs = 0;
bool loggedUnsetClock = false;

void applyPresence(bool present, PresenceSource source, unsigned long now) {
  haveRadarReport = true;
  lastSource = source;
  if (source == SOURCE_UART) {
    lastUartReportMs = now;
  }

  if (present == radarPresent && haveRadarReport) {
    // 状态没变。若仍有人，离开计时本来就不该在走；保持有人计时不动。
    if (present) {
      leaveTiming = false;
    }
    return;
  }

  radarPresent = present;
  if (present) {
    leaveTiming = false;
    if (!sessionOn) {
      sessionOn = true;
      presenceStartedMs = now;
    }
    // 5 秒内又报有人：不重开有人计时，颜色和亮度按第一次发现人体之后的时间继续。
  } else if (sessionOn) {
    leaveTiming = true;
    leaveStartedMs = now;
  }
}

void handleAsciiLine(const char *line, unsigned long now) {
  if (strcmp(line, "ON") == 0) {
    applyPresence(true, SOURCE_UART, now);
  } else if (strcmp(line, "OFF") == 0) {
    applyPresence(false, SOURCE_UART, now);
  }
}

void feedAscii(char c, unsigned long now) {
  if (c == '\r') {
    return;
  }
  if (c == '\n') {
    if (lineLen > 0) {
      lineBuf[lineLen] = '\0';
      handleAsciiLine(lineBuf, now);
      lineLen = 0;
    }
    return;
  }
  if (lineLen + 1 < sizeof(lineBuf)) {
    lineBuf[lineLen++] = c;
  } else {
    lineLen = 0;
  }
}

void feedBinary(uint8_t b, unsigned long now) {
  if (!inFrame) {
    if (b == FRAME_HEADER[headerMatch]) {
      headerMatch++;
      if (headerMatch == 4) {
        inFrame = true;
        frameLen = 0;
        frameNeed = 0;
        headerMatch = 0;
      }
    } else {
      headerMatch = (b == FRAME_HEADER[0]) ? 1 : 0;
    }
    return;
  }

  if (frameLen < sizeof(frameBuf)) {
    frameBuf[frameLen++] = b;
  } else {
    inFrame = false;
    frameLen = 0;
    return;
  }

  // 头之后：2 字节长度，然后是检测结果在内的数据，再加 4 字节帧尾。
  if (frameLen == 2) {
    uint16_t payload = (uint16_t)frameBuf[0] | ((uint16_t)frameBuf[1] << 8);
    if (payload < 3 || payload > 40) {
      inFrame = false;
      frameLen = 0;
      return;
    }
    frameNeed = (uint16_t)(2 + payload + 4);
  }

  if (frameNeed > 0 && frameLen >= frameNeed) {
    bool tailOk = frameBuf[frameNeed - 4] == 0xF8 &&
                  frameBuf[frameNeed - 3] == 0xF7 &&
                  frameBuf[frameNeed - 2] == 0xF6 &&
                  frameBuf[frameNeed - 1] == 0xF5;
    if (tailOk) {
      uint8_t result = frameBuf[2];
      if (result == 0x01) {
        applyPresence(true, SOURCE_UART, now);
      } else if (result == 0x00) {
        applyPresence(false, SOURCE_UART, now);
      }
    }
    inFrame = false;
    frameLen = 0;
    frameNeed = 0;
  }
}

void pollRadar(unsigned long now) {
  while (radarSerial.available() > 0) {
    int raw = radarSerial.read();
    if (raw < 0) {
      break;
    }
    uint8_t b = (uint8_t)raw;
    feedBinary(b, now);
    // 二进制帧进行中时，帧内字节不当成 ASCII。帧外的可打印字符仍按行解析。
    if (!inFrame && headerMatch == 0 && b != 0xF4) {
      feedAscii((char)b, now);
    }
  }

  bool uartFresh = lastSource == SOURCE_UART && (now - lastUartReportMs) < UART_STALE_MS;
  if (uartFresh) {
    // 串口还在报：缺字节或两帧之间的空隙保持上一份完整结果，不把空隙当成离开。
    return;
  }

  // 还没收到串口，或串口已经停报：用 OT2。高电平有人，低电平无人。
  // OT2 从高变低视为雷达报无人，这时才开始 5 秒离开计时。
  bool ot2Present = digitalRead(RADAR_OT2_PIN) == HIGH;
  if (!haveRadarReport || ot2Present != radarPresent || lastSource != SOURCE_OT2) {
    if (!haveRadarReport && !ot2Present) {
      // 上电后 OT2 仍为低，且还没有串口结果：保持灯灭，不把“尚未发现”记成一次离开。
      return;
    }
    applyPresence(ot2Present, SOURCE_OT2, now);
  }
}

void applyShanghaiTz() {
  // 中国无夏令时；按 Asia/Shanghai 壁钟解释 settimeofday 写入的本地时间。
  setenv("TZ", "CST-8", 1);
  tzset();
}

bool isDaytimeNow(struct tm *outLocal) {
  if (!wallClockSet) {
    return false;
  }
  time_t nowSec = time(nullptr);
  if (nowSec < 100000) {
    // 明显未初始化的 epoch，当作未设时。
    return false;
  }
  struct tm localTm;
  localtime_r(&nowSec, &localTm);
  if (outLocal != nullptr) {
    *outLocal = localTm;
  }
  int minutes = localTm.tm_hour * 60 + localTm.tm_min;
  int dayStart = DAY_START_HOUR * 60;
  int dayEnd = DAY_END_HOUR * 60;
  return minutes >= dayStart && minutes < dayEnd;
}

bool lightingAllowed() {
  if (!wallClockSet) {
    if (!loggedUnsetClock) {
      Serial.println(F("TIME unset: daytime gate inactive; lighting allowed until TIME is set"));
      loggedUnsetClock = true;
    }
    return true;
  }
  struct tm localTm;
  if (isDaytimeNow(&localTm)) {
    return false;
  }
  return true;
}

void printLocalTime() {
  applyShanghaiTz();
  time_t nowSec = time(nullptr);
  struct tm localTm;
  localtime_r(&nowSec, &localTm);
  char buf[40];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &localTm);
  Serial.print(F("Local time (CST-8 / Asia/Shanghai wall): "));
  Serial.println(buf);
  Serial.print(F("wallClockSet="));
  Serial.println(wallClockSet ? F("1") : F("0"));
}

bool parseAndSetTime(const char *args) {
  // TIME YYYY-MM-DD HH:MM:SS  （按 Asia/Shanghai 壁钟写入）
  int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
  if (sscanf(args, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second) != 6) {
    return false;
  }
  if (year < 2020 || year > 2099 || month < 1 || month > 12 || day < 1 || day > 31 ||
      hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) {
    return false;
  }

  applyShanghaiTz();
  struct tm t = {};
  t.tm_year = year - 1900;
  t.tm_mon = month - 1;
  t.tm_mday = day;
  t.tm_hour = hour;
  t.tm_min = minute;
  t.tm_sec = second;
  t.tm_isdst = 0;
  time_t epoch = mktime(&t);
  if (epoch < 0) {
    return false;
  }
  struct timeval tv = {};
  tv.tv_sec = epoch;
  tv.tv_usec = 0;
  if (settimeofday(&tv, nullptr) != 0) {
    return false;
  }
  wallClockSet = true;
  loggedUnsetClock = false;
  Serial.println(F("OK time set"));
  printLocalTime();
  return true;
}

void handleHostCommand(const char *line) {
  if (strncmp(line, "TIME ", 5) == 0) {
    if (!parseAndSetTime(line + 5)) {
      Serial.println(F("ERR use: TIME YYYY-MM-DD HH:MM:SS"));
    }
    return;
  }
  if (strcmp(line, "TIME?") == 0 || strcmp(line, "GET_TIME") == 0) {
    printLocalTime();
    return;
  }
  if (strcmp(line, "HELP") == 0) {
    Serial.println(F("Commands:"));
    Serial.println(F("  TIME YYYY-MM-DD HH:MM:SS  set Asia/Shanghai wall clock"));
    Serial.println(F("  TIME?                     print current clock / set flag"));
    Serial.println(F("  HELP                      this text"));
    return;
  }
}

void pollHostSerial() {
  while (Serial.available() > 0) {
    int raw = Serial.read();
    if (raw < 0) {
      break;
    }
    char c = (char)raw;
    if (c == '\r') {
      continue;
    }
    if (c == '\n') {
      if (hostLineLen > 0) {
        hostLineBuf[hostLineLen] = '\0';
        handleHostCommand(hostLineBuf);
        hostLineLen = 0;
      }
      continue;
    }
    if (hostLineLen + 1 < sizeof(hostLineBuf)) {
      hostLineBuf[hostLineLen++] = c;
    } else {
      hostLineLen = 0;
    }
  }
}

LightStage stageFor(unsigned long now) {
  LightStage stage = {0, 0, 0, 0};
  if (!sessionOn) {
    return stage;
  }
  if (leaveTiming && (now - leaveStartedMs) >= LEAVE_OFF_MS) {
    sessionOn = false;
    leaveTiming = false;
    radarPresent = false;
    return stage;
  }

  // 白天门控：即使会话仍在，也不输出颜色（保持灭）。
  if (!lightingAllowed()) {
    return stage;
  }

  unsigned long heldMs = now - presenceStartedMs;
  if (heldMs > MORE_THAN_10S_MS) {
    stage.brightness = BRIGHTNESS_MAX;
    stage.red = COLOR_WHITE_R;
    stage.green = COLOR_WHITE_G;
    stage.blue = COLOR_WHITE_B;
    return stage;
  }
  if (heldMs > MORE_THAN_5S_MS) {
    stage.brightness = BRIGHTNESS_75;
    stage.red = COLOR_ORANGE_R;
    stage.green = COLOR_ORANGE_G;
    stage.blue = COLOR_ORANGE_B;
    return stage;
  }
  stage.brightness = BRIGHTNESS_50;
  stage.red = COLOR_RED_R;
  stage.green = COLOR_RED_G;
  stage.blue = COLOR_RED_B;
  return stage;
}

bool sameStage(const LightStage &left, const LightStage &right) {
  return left.brightness == right.brightness &&
         left.red == right.red &&
         left.green == right.green &&
         left.blue == right.blue;
}

void showStage(const LightStage &stage) {
  if (sameStage(stage, shownStage)) {
    return;
  }
  shownStage = stage;
  strip.setBrightness(stage.brightness);
  uint32_t color = strip.Color(stage.red, stage.green, stage.blue);
  for (uint16_t i = 0; i < LED_COUNT; i++) {
    strip.setPixelColor(i, color);
  }
  strip.show();
}

void ledsOff() {
  LightStage off = {0, 0, 0, 0};
  showStage(off);
}

void enterDeepSleepScan() {
  ledsOff();
  Serial.println(F("Deep sleep 3s until next presence scan"));
  Serial.flush();
  delay(20);
  esp_sleep_enable_timer_wakeup(SLEEP_SCAN_US);
  esp_deep_sleep_start();
}

bool coldBootWake() {
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  return cause != ESP_SLEEP_WAKEUP_TIMER;
}

void setup() {
  Serial.begin(115200);
  delay(50);

  applyShanghaiTz();

  pinMode(RADAR_OT2_PIN, INPUT);
  radarSerial.begin(RADAR_BAUD, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN);
  strip.begin();
  strip.setBrightness(0);
  strip.clear();
  strip.show();
  shownStage = {0, 0, 0, 0};

  Serial.println(F("presence_led_light power-save boot"));
  Serial.print(F("wake cause="));
  Serial.println((int)esp_sleep_get_wakeup_cause());
  if (!wallClockSet) {
    Serial.println(F("TIME unset: daytime gate inactive; lighting allowed until TIME is set"));
    Serial.println(F("Set with: TIME YYYY-MM-DD HH:MM:SS"));
    loggedUnsetClock = true;
  } else {
    printLocalTime();
  }

  if (coldBootWake()) {
    stayAwake = true;
    coldBootDeadlineMs = millis() + COLD_BOOT_AWAKE_MS;
    Serial.println(F("Cold boot: stay awake 15s for TIME / first scan"));
  } else {
    // Timer wake：先采一小段雷达，有人且允许亮灯则转清醒会话，否则再睡。
    unsigned long scanStart = millis();
    while ((millis() - scanStart) < SCAN_WINDOW_MS) {
      unsigned long now = millis();
      pollHostSerial();
      pollRadar(now);
      delay(5);
    }
    unsigned long now = millis();
    if (radarPresent && lightingAllowed()) {
      stayAwake = true;
      sessionOn = true;
      presenceStartedMs = now;
      leaveTiming = false;
      Serial.println(F("Presence at night/unset: stay awake for LED stages"));
    } else {
      if (radarPresent && !lightingAllowed()) {
        Serial.println(F("Presence in daytime window: LEDs stay off, sleep again"));
      }
      enterDeepSleepScan();
    }
  }
}

void loop() {
  unsigned long now = millis();
  pollHostSerial();
  pollRadar(now);

  // 白天门控：有人也不开灯，不进入亮度会话；冷启动窗口除外以便设时。
  bool inColdBootWindow =
      coldBootDeadlineMs != 0 && (long)(now - coldBootDeadlineMs) < 0;
  if (!lightingAllowed()) {
    if (sessionOn || radarPresent) {
      sessionOn = false;
      leaveTiming = false;
      ledsOff();
      if (!inColdBootWindow) {
        Serial.println(F("Daytime gate: presence ignored for LEDs, sleeping"));
        enterDeepSleepScan();
      }
    }
  }

  LightStage stage = stageFor(now);
  showStage(stage);

  // 有人会话进行中（含离开 5 秒倒计时）：保持清醒跑阶段计时。
  if (sessionOn && lightingAllowed()) {
    return;
  }

  // 冷启动窗口：给串口设时时间。
  if (inColdBootWindow) {
    return;
  }
  coldBootDeadlineMs = 0;

  // 无人 / 白天已处理完：回到 3 秒 deep-sleep 扫描。
  enterDeepSleepScan();
}
