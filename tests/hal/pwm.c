#ifdef NDEBUG
#error PWM tests require assertions
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "esp32s3_hal.h"

// ESP-IDF v6.0.2 components/soc/esp32s3/register/soc/{reg_base,ledc_reg,
// gpio_reg,system_reg}.h and include/soc/gpio_sig_map.h. Treat command
// bits as write-only. Simulate completion separately from each request.
enum {
    CLOCK = 0x600c0018, RESET = 0x600c0020, LEDC = 1u << 11,
    CONF0 = 0x60019000, HPOINT = 0x60019004, DUTY = 0x60019008,
    CONF1 = 0x6001900c, TIMER = 0x600190a0, RAW = 0x600190c0,
    CLEAR = 0x600190cc, SOURCE = 0x600190d0,
    ROUTE4 = 0x60004564, ROUTE38 = 0x600045ec
};

static uint32_t clocks = 0x8001, resets = 0x2002, channel, raw, source, timer;
static unsigned accesses, writes, updates, resets_seen, enabled, staged;
static int drop_clock, drop_source;
static uint32_t expected_timer, expected_duty, expected_pad;

uint32_t esp_blood_load32(uint32_t address)
{
    ++accesses;
    if (address == CLOCK) return clocks;
    if (address == RESET) return resets;
    assert((clocks & LEDC) && !(resets & LEDC));
    switch (address) {
    case CONF0: return channel;
    case TIMER: return timer;
    case SOURCE: return source;
    case RAW: return raw;
    case ROUTE4:
    case ROUTE38:
        assert(address == expected_pad);
        return 0xa5a5ffff;
    default: assert(0); return 0;
    }
}

void esp_blood_store32(uint32_t address, uint32_t value)
{
    ++accesses;
    ++writes;
    if (address == CLOCK) {
        assert(value == (0x8001 | LEDC));
        if (!drop_clock) clocks = value;
        return;
    }
    assert(clocks & LEDC);
    if (address == RESET) {
        assert((value & ~LEDC) == 0x2002);
        if (value & LEDC) {
            ++resets_seen;
            source = channel = timer = raw = enabled = staged = 0;
        } else {
            assert(resets & LEDC);
        }
        resets = value;
        return;
    }
    assert(!(resets & LEDC));
    switch (address) {
    case SOURCE:
        assert(value == 3);
        if (!drop_source) source = value;
        break;
    case TIMER:
        assert(source == 3 && value == ((1u << 25) | expected_timer));
        timer = value & ~(1u << 25);
        break;
    case HPOINT:
        assert(timer && value == 0);
        enabled = 1;
        break;
    case CLEAR:
        assert(value == 16);
        raw &= ~value;
        break;
    case DUTY:
        assert(enabled && value == (expected_duty << 4));
        staged = 1;
        break;
    case CONF1:
        assert(staged == 1 && !(raw & 16) && channel == 4);
        assert(value == 0xc0100400); // START, INC, one step, one cycle, zero scale
        staged = 2;
        break;
    case CONF0:
        assert(value == 4 || value == 20 || value == 16);
        if (value == 20) {
            assert(staged == 2);
            staged = 0;
            ++updates;
        }
        channel = value & ~16u;
        break;
    case ROUTE4:
    case ROUTE38:
        assert(address == expected_pad && value == 0xa5a5f049);
        expected_pad = 0;
        break;
    default: assert(0);
    }
}

static void check(int32_t result, int32_t expected)
{
    assert(blood_last_trap_code() == 0 && result == expected);
    if (expected == -1) assert(accesses == 0);
    if (expected == -3 && !drop_clock && !drop_source) assert(writes == 0);
    accesses = writes = 0;
}

int main(void)
{
    const int32_t bad_hz[] = {INT32_MIN, 0, 38, 39063, INT32_MAX};
    for (unsigned i = 0; i < sizeof(bad_hz) / sizeof(*bad_hz); ++i)
        check(esp32s3_pwm_start(bad_hz[i], 128), -1);
    const int32_t bad_duty[] = {INT32_MIN, -1, 1025, INT32_MAX};
    for (unsigned i = 0; i < sizeof(bad_duty) / sizeof(*bad_duty); ++i) {
        check(esp32s3_pwm_start(1000, bad_duty[i]), -1);
        check(esp32s3_pwm_duty(bad_duty[i]), -1);
    }
    const int32_t bad_pins[] = {INT32_MIN, -1, 0, 3, 19, 22, 33, 47, 49, INT32_MAX};
    for (unsigned i = 0; i < sizeof(bad_pins) / sizeof(*bad_pins); ++i)
        check(esp32s3_pwm_route(bad_pins[i]), -1);

    check(esp32s3_pwm_route(4), -3);
    check(esp32s3_pwm_duty(512), -3);
    check(esp32s3_pwm_stop(), -3);
    drop_clock = 1;
    check(esp32s3_pwm_start(1000, 512), -3);
    assert(resets_seen == 0);
    drop_clock = 0;
    drop_source = 1;
    check(esp32s3_pwm_start(1000, 512), -3);
    assert(resets_seen == 1 && !source && !timer);
    drop_source = 0;

    // Independent encodings for the minimum, a fractional divider rounded
    // up, 1 kHz and the largest integer frequency in the fixed 10-bit range.
    const int32_t frequencies[] = {39, 6000, 1000, 39062};
    const uint32_t timers[] = {0x3e99aa, 0x683a, 0x2710a, 0x100a};
    for (unsigned i = 0; i < 4; ++i) {
        expected_timer = timers[i];
        expected_duty = i == 0 ? 1024 : 0;
        check(esp32s3_pwm_start(frequencies[i], expected_duty), 0);
        assert(resets_seen == i + 2 && channel == 4 && timer == expected_timer);
        check(esp32s3_pwm_start(50, 200), -3);
        expected_pad = i % 2 ? ROUTE38 : ROUTE4;
        check(esp32s3_pwm_route(i % 2 ? 38 : 4), 0);
        assert(!expected_pad);
        raw = 16;
        source = 1; // APB clock
        check(esp32s3_pwm_duty(0), -3);
        source = 3;
        timer |= 1u << 22; // paused timer
        check(esp32s3_pwm_duty(0), -3);
        timer = 0x0ffa; // 255 is below the minimum 10.8 divider
        check(esp32s3_pwm_route(4), -3);
        timer = 0x000a;
        check(esp32s3_pwm_route(4), -3);
        timer = expected_timer;
        channel = 5; // bound to a different timer
        check(esp32s3_pwm_route(4), -3);
        channel = 4;
        resets |= LEDC;
        check(esp32s3_pwm_stop(), -3);
        resets &= ~LEDC;
        raw = 0xffffffef; // unrelated completion flags never count
        check(esp32s3_pwm_duty(512), -3);
        for (expected_duty = 0; expected_duty <= 1024; ++expected_duty) {
            raw |= 16;
            check(esp32s3_pwm_duty(expected_duty), 0);
            assert(raw == 0xffffffef);
        }
        check(esp32s3_pwm_stop(), 0);
        assert(channel == 0 && updates == (i + 1) * 1026);
        check(esp32s3_pwm_duty(0), -3);
        check(esp32s3_pwm_route(4), -3);
    }
    puts("ESP32-S3 LEDC PWM passed divider, duty, matrix, busy and stop checks");
}
