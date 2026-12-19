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
  有人时保持清醒，跑红@50% / 橙@75% / 白@100% 阶段；
  无人满 5 秒灭灯后回到 3 秒 deep-sleep 扫描。
  连续点亮满 60 秒后全灭，回到 3 秒 deep-sleep 扫描；
  再次发现有人时从红@50% 重新开始。
  无白天时段门控，无串口设时。

  当前接线雷达常供电。若要进一步省电，需另加 GPIO 开关雷达 VCC（本固件不改接线）。
*/

#include <Adafruit_NeoPixel.h>
#include <esp_sleep.h>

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
static const unsigned long LIGHT_CYCLE_ON_MS = 60000;
// 串口超过这么久没有新的完整结果，才改用 OT2 的有人/无人电平。
static const unsigned long UART_STALE_MS = 1500;

// 空闲扫描：deep sleep 周期（秒）与每次醒来采样窗口。
static const uint64_t SLEEP_SCAN_US = 3ULL * 1000000ULL;
static const unsigned long SCAN_WINDOW_MS = 400;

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

struct LightStage {
  uint8_t brightness;
  uint8_t red;
  uint8_t green;
  uint8_t blue;
};

LightStage shownStage = {0, 0, 0, 0};

char lineBuf[48];
uint8_t lineLen = 0;

static const uint8_t FRAME_HEADER[4] = {0xF4, 0xF3, 0xF2, 0xF1};
uint8_t frameBuf[48];
uint8_t frameLen = 0;
uint8_t headerMatch = 0;
bool inFrame = false;
uint16_t frameNeed = 0;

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

void scanThenDecide() {
  unsigned long scanStart = millis();
  while ((millis() - scanStart) < SCAN_WINDOW_MS) {
    unsigned long now = millis();
    pollRadar(now);
    delay(5);
  }
  unsigned long now = millis();
  if (radarPresent) {
    sessionOn = true;
    presenceStartedMs = now;
    leaveTiming = false;
    Serial.println(F("Presence detected: stay awake for LED stages"));
  } else {
    enterDeepSleepScan();
  }
}

void setup() {
  Serial.begin(115200);
  delay(50);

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

  // 冷启动与 timer wake 同一路径：先扫一小段雷达，有人则清醒跑阶段，否则再睡。
  scanThenDecide();
}

void loop() {
  unsigned long now = millis();
  pollRadar(now);

  // 连续点亮满 60 秒：灭灯回到 3 秒 deep-sleep 扫描，下次发现有人从红@50% 重新开始。
  if (sessionOn && (now - presenceStartedMs) >= LIGHT_CYCLE_ON_MS) {
    Serial.println(F("60s lighting cycle done: rest via deep sleep scan"));
    enterDeepSleepScan();
  }

  LightStage stage = stageFor(now);
  showStage(stage);

  // 有人会话进行中（含离开 5 秒倒计时）：保持清醒跑阶段计时。
  if (sessionOn) {
    return;
  }

  // 无人：回到 3 秒 deep-sleep 扫描。
  enterDeepSleepScan();
}
