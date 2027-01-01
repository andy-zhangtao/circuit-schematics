// Running Bean Rev D EVT1 only. Cortex-M4, reset clock 64 MHz, no interrupts.
#include <stdbool.h>
#include <stdint.h>

static _Noreturn void halt(void) {
    for (;;) __asm volatile("wfi");
}

_Noreturn void reset(void);
__attribute__((section(".vectors"), used))
static const uintptr_t vectors[64] = {
    0x20040000, (uintptr_t)reset, [2 ... 63] = (uintptr_t)halt
};

#define REG(addr) (*(volatile uint32_t *)(addr))
#define SYST_CVR REG(0xe000e018u)
#define P0 0x50000000u
#define P1 0x50000300u
#define CONFIG(port, pin) REG((port) + 0x700u + 4u * (pin))
#define OUTSET(port) REG((port) + 0x508u)
#define OUTCLR(port) REG((port) + 0x50cu)
#define INPUT REG(P0 + 0x510u)
#define BIT(n) (1u << (n))

// SysTick counts down modulo 2^24. Keep each delay below 262 ms.
static void us(unsigned time) {
    uint32_t start = SYST_CVR;
    while (((start - SYST_CVR) & 0xffffffu) < time * 64u) {}
}

static void ms(unsigned time) {
    while (time--) us(1000);
}

enum { LED1 = 8, LED2 = 12, LED3 = 3, LED4 = 11 }; // LED4 alone on P1
enum { SDA = 26, SCL = 6, CS = 20, SCK = 13, MOSI = 22, MISO = 24 };
enum { OUTPUT = 3, OPEN_DRAIN = 1 | (6 << 8) }; // S0D1, input connected

static void leds(unsigned mask) {
    OUTCLR(P0) = BIT(LED1) | BIT(LED2) | BIT(LED3);
    OUTCLR(P1) = BIT(LED4);
    if (mask & 1) OUTSET(P0) = BIT(LED1);
    if (mask & 2) OUTSET(P0) = BIT(LED2);
    if (mask & 4) OUTSET(P0) = BIT(LED3);
    if (mask & 8) OUTSET(P1) = BIT(LED4);
}

static void line(unsigned pin, bool high) {
    if (high) OUTSET(P0) = BIT(pin);
    else OUTCLR(P0) = BIT(pin);
    us(6);
}

static bool scl_high(void) {
    line(SCL, true);
    for (unsigned i = 0; i < 100; i++) {
        if (INPUT & BIT(SCL)) {
            us(6);
            return true;
        }
        us(10);
    }
    return false;
}

static bool start(void) {
    line(SDA, true);
    if (!scl_high() || !(INPUT & BIT(SDA))) return false;
    line(SDA, false);
    line(SCL, false);
    return true;
}

// Send 0/1, or release SDA to sample an ACK or data bit. -1 = timeout.
static int pulse(bool release) {
    line(SDA, release);
    if (!scl_high()) return -1;
    int bit = !!(INPUT & BIT(SDA));
    line(SCL, false);
    return bit;
}

static bool send_byte(unsigned value) {
    for (unsigned mask = 128; mask; mask >>= 1) {
        int bit = !!(value & mask);
        if (pulse(bit) != bit) return false;
    }
    return pulse(true) == 0;
}

static bool id_matches(unsigned addr, unsigned reg, unsigned expected) {
    if (!start()) return false;
    bool ok = send_byte(addr << 1) && send_byte(reg) &&
              start() && send_byte((addr << 1) | 1);
    unsigned value = 0;
    for (unsigned i = 0; ok && i < 8; i++) {
        int bit = pulse(true);
        ok = bit >= 0;
        if (ok) value = (value << 1) | (unsigned)bit;
    }
    if (ok) ok = pulse(true) == 1; // master NACK
    line(SCL, false);
    line(SDA, false);
    bool stopped = scl_high();
    line(SDA, true);
    return ok && stopped && (INPUT & BIT(SDA)) && value == expected;
}

static bool flash_matches(void) {
    // Mode 0, MSB first. One transaction: 9F, then 24 dummy clocks.
    uint32_t value = 0;
    line(CS, false);
    for (uint32_t mask = BIT(31); mask; mask >>= 1) {
        line(MOSI, 0x9f000000u & mask);
        line(SCK, true);
        value = (value << 1) | !!(INPUT & BIT(MISO));
        line(SCK, false);
    }
    line(CS, true);
    return (value & 0xffffffu) == 0xef4018u;
}

_Noreturn void reset(void) {
    if (REG(0x10000100u) != 0x52840u) halt(); // FICR.INFO.PART, not board ID
    REG(0xe000e014u) = 0xffffffu;
    SYST_CVR = 0;
    REG(0xe000e010u) = 5; // processor clock, no SysTick interrupt

    leds(0);
    CONFIG(P0, LED1) = CONFIG(P0, LED2) = CONFIG(P0, LED3) = OUTPUT;
    CONFIG(P1, LED4) = OUTPUT;
    OUTSET(P0) = BIT(SDA) | BIT(SCL) | BIT(CS);
    CONFIG(P0, SDA) = CONFIG(P0, SCL) = OPEN_DRAIN;
    CONFIG(P0, CS) = OUTPUT;
    OUTCLR(P0) = BIT(SCK) | BIT(MOSI);
    CONFIG(P0, SCK) = CONFIG(P0, MOSI) = OUTPUT;
    CONFIG(P0, MISO) = 0;

    for (;;) {
        for (unsigned lamp = 1; lamp <= 8; lamp <<= 1) {
            leds(lamp);
            ms(350);
            leds(0);
            ms(100);
        }
        unsigned result = 0;
        if (id_matches(0x6a, 0x0f, 0x6a)) result |= 1;
        if (id_matches(0x76, 0x0d, 0x11)) result |= 2;
        if (flash_matches()) result |= 4;
        leds(result | 8); // LED4 marks the result window, even if all fail
        ms(3000);
        leds(0);
        ms(1000);
    }
}
