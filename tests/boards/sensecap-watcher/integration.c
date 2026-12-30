#ifdef NDEBUG
#error Watcher integration tests require assertions
#endif

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "esp32s3_hal.h"
#include "watcher.h"

#define CHECK(expr, expected) do { assert((expr) == (expected)); assert(!blood_last_trap_code()); } while (0)

// Both packages run their Blood implementations. Only the final MMIO service
// is simulated. Independent offsets from ESP-IDF v6.0.2 components/soc/esp32s3/
// register/soc/{reg_base,system_reg,gpio_reg,io_mux_reg,i2c_reg,ledc_reg}.h.
enum {
    GPIO = 0x60004000, MUX = 0x60009004, I2C = 0x60013000, LEDC = 0x60019000,
    CLOCK = 0x600c0018, RESET = 0x600c0020, INPUT = GPIO + 0x40,
    CTR = I2C + 4, STATUS = I2C + 8, FIFO = I2C + 0x18, DATA = I2C + 0x1c,
    RAW = I2C + 0x20, CLEAR = I2C + 0x24, CMD = I2C + 0x58,
    DUTY = LEDC + 0x1c, EVENTS = LEDC + 0xc0, COMPLETE = 0x80, NACK = 0x400,
};
static uint32_t gpio[0x620 / 4], mux[49], i2c[0x78 / 4], ledc[0xd4 / 4], clock_en, reset;
static uint32_t tx[3], expander[8], response = COMPLETE;
static unsigned queued, starts, polls;
static bool toggle_a, block_clock;

static uint32_t *word(uint32_t addr)
{
    assert(!(addr & 3));
    if (addr == CLOCK) return &clock_en;
    if (addr == RESET) return &reset;
    if (addr - GPIO < sizeof gpio) return &gpio[(addr - GPIO) / 4];
    if (addr - MUX < sizeof mux) return &mux[(addr - MUX) / 4];
    if (addr - I2C < sizeof i2c) return &i2c[(addr - I2C) / 4];
    assert(addr - LEDC < sizeof ledc);
    return &ledc[(addr - LEDC) / 4];
}
#define REG(address) (*word(address))

// Seeed-Studio/SenseCAP-Watcher-Firmware 8e37f7cc, components/sensecap-watcher/
// include/sensecap-watcher.h and sensecap-watcher.c. I2C0 SDA47/SCL48,
// encoder A41/B42, button P0.3 on PCA9535 at 0x21, backlight GPIO8.
enum { SDA = 1 << 15, SCL = 1 << 16, A = 1 << 9, B = 1 << 10 };

static void start_transfer(void)
{
    // ESP32-S3 TRM v1.8 §§27.4.9–10. Require register selection followed
    // by a repeated START, a one-byte read with NACK, and STOP. Reject
    // every data write, including any attempt to change a power rail.
    static const uint32_t read_one[] = {0x3000, 0x902, 0x3000, 0x901, 0x1c01, 0x1000};
    assert(queued == 3 && tx[0] == 0x42 && tx[2] == 0x43);
    assert(tx[1] == 6 || tx[1] == 4 || tx[1] == 0);
    for (unsigned i = 0; i < sizeof read_one / sizeof read_one[0]; ++i) {
        assert(REG(CMD + 4 * i) == read_one[i]);
        if (response == COMPLETE) REG(CMD + 4 * i) |= 1u << 31;
    }
    ++starts;
    polls = 0;
    REG(RAW) |= response;
    REG(STATUS) = response == COMPLETE ? 1u << 8 : 0;
    REG(DATA) = expander[tx[1]];
}

uint32_t esp_blood_load32(uint32_t addr)
{
    uint32_t value = REG(addr);
    if (addr == INPUT && toggle_a) {
        REG(INPUT) ^= A;
        toggle_a = false;
    }
    if (addr == RAW) ++polls;
    if (addr == DATA) {
        assert(REG(STATUS) == 1u << 8);
        REG(STATUS) = 0;
    }
    return value;
}

void esp_blood_store32(uint32_t addr, uint32_t value)
{
    switch (addr) {
    case CLOCK:
        if (!block_clock) clock_en = value;
        return;
    case GPIO + 0x14: REG(GPIO + 0x10) |= value; return;  // OUT1_W1TS
    case GPIO + 0x30:                                    // ENABLE1_W1TS
        assert((REG(GPIO + 0x10) & value) == value);
        REG(GPIO + 0x2c) |= value;
        return;
    case GPIO + 0x34: REG(GPIO + 0x2c) &= ~value; return;
    case FIFO:
        if (value & 0x2000) queued = 0;
        if (value & 0x1000) REG(STATUS) = 0;
        break;
    case DATA:
        assert(queued < 3);
        tx[queued++] = value;
        REG(STATUS) = queued << 18;
        return;
    case CLEAR: REG(RAW) &= ~value; return;
    case CTR:
        REG(CTR) = value & ~0x820u;
        if (value & 0x20) start_transfer();
        return;
    case LEDC + 0xcc: REG(EVENTS) &= ~value; return;
    }
    REG(addr) = value;
}

static void check_bus(void)
{
    REG(INPUT) = SCL;
    CHECK(watcher_bus_init(), -8);
    REG(INPUT) = SDA;
    CHECK(watcher_bus_init(), -8);
    assert(!clock_en && !REG(CTR));

    REG(INPUT) = SDA | SCL;
    block_clock = true;
    CHECK(watcher_bus_init(), -3);
    assert(!REG(CTR) && !REG(GPIO + 0x154 + 4 * 89));
    block_clock = false;
    CHECK(watcher_bus_init(), 0);
    assert(clock_en == (1u << 7) && !reset);
    assert(REG(I2C + 0x54) == 1u << 21 && REG(I2C) == 49 && REG(CTR) == 0x13);
    assert(REG(GPIO + 0x2c) == (SDA | SCL));
    // ESP-IDF v6.0.2 esp32s3/include/soc/gpio_sig_map.h, I2CEXT0 SCL/SDA.
    for (unsigned pin = 47; pin <= 48; ++pin) {
        unsigned signal = pin == 47 ? 90 : 89;
        assert(mux[pin] == 0x1200 && REG(GPIO + 0x74 + 4 * pin) == 4);
        assert(REG(GPIO + 0x154 + 4 * signal) == (0x80 | pin));
        assert(REG(GPIO + 0x554 + 4 * pin) == signal);
    }
    assert(!starts);
}

static void check_button(void)
{
    // TI PCA9535 SCPS129K §8.3.2.3. Registers 6, 4 and 0 are direction,
    // polarity inversion and input respectively. P0.3 is active low.
    CHECK(watcher_button(0), -1);
    REG(STATUS) = 0x10;
    CHECK(watcher_button(2), -3);
    assert(!starts);
    REG(STATUS) = 0;
    expander[6] = 0xf7;
    CHECK(watcher_button(2), -8);
    assert(starts == 1);
    expander[6] = 0xff;
    expander[0] = 0xf7;
    CHECK(watcher_button(2), 1);
    expander[0] = 0xff;
    CHECK(watcher_button(2), 0);
    expander[4] = 8;
    CHECK(watcher_button(2), 1);
    assert(starts == 10);

    response = NACK;
    CHECK(watcher_button(2), -4);
    assert(starts == 11);
    response = 0;
    CHECK(watcher_button(3), -2);
    assert(starts == 12 && polls == 3);
}

static void check_wheel(void)
{
    // CodeCraft e9305c77 Watcher bsp_knob.c, PCNT phase edge actions.
    static const unsigned phases[] = {A, A | B, B, 0};
    CHECK(watcher_wheel_init(), 0);
    assert(mux[41] == 0x1200 && mux[42] == 0x1200);
    assert(REG(GPIO + 0x2c) == (SDA | SCL));
    int32_t prev = watcher_wheel_read();
    assert(prev == 0 && !blood_last_trap_code());
    for (unsigned i = 0; i < sizeof phases / sizeof phases[0]; ++i) {
        REG(INPUT) = SDA | SCL | phases[i];
        int32_t now = watcher_wheel_read();
        assert(!blood_last_trap_code());
        CHECK(watcher_wheel_step(prev, now), 1);
        CHECK(watcher_wheel_step(now, prev), -1);
        prev = now;
    }
    toggle_a = true;
    CHECK(watcher_wheel_read(), -8);
}

static void check_backlight(void)
{
    // Seeed 8e37f7cc bsp_lcd_backlight_init. LEDC channel 1, timer 1,
    // 5 kHz, 10 bits. XTAL divider in units of 1/256. GPIO signal 74
    // per ESP-IDF v6.0.2 esp32s3/include/soc/gpio_sig_map.h.
    CHECK(watcher_backlight_init(), 0);
    assert(clock_en == ((1u << 7) | (1u << 11)) && !reset);
    assert(REG(GPIO + 0x0c) == (1u << 8) && REG(GPIO + 0x24) == (1u << 8));
    assert(mux[8] == 0x1000 && REG(GPIO + 0x554 + 4 * 8) == 74);
    assert(REG(LEDC + 0xd0) == 3 && (REG(LEDC + 0xa8) & 0x01ffffff) == (2000 << 4 | 10));
    assert((REG(LEDC + 0x14) & 7) == 5 && !REG(DUTY));
    CHECK(watcher_backlight_init(), -3);
    assert(REG(GPIO + 0x554 + 4 * 8) == 74);
    CHECK(watcher_backlight_set(50), -3);
    assert(!REG(DUTY));
    REG(EVENTS) = 1u << 5;
    CHECK(watcher_backlight_set(50), 0);
    assert(!REG(EVENTS) && REG(DUTY) == 512 << 4);
    REG(EVENTS) = 1u << 5;
    CHECK(watcher_backlight_set(120), 0);
    assert(REG(DUTY) == 1024 << 4);
    REG(EVENTS) = 1u << 5;
    CHECK(watcher_backlight_set(-1), 0);
    assert(!REG(DUTY));
}

int main(void)
{
    check_bus();
    check_button();
    unsigned before = starts;
    check_wheel();
    check_backlight();
    assert(starts == before);
    puts("Watcher BSP + ESP32-S3 HAL host MMIO integration passed");
    return 0;
}
