#ifdef NDEBUG
#error I2C tests require assertions
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "esp32s3_hal.h"

// Independent I2C1 model. ESP-IDF v6.0.2 components/soc/esp32s3/register/soc/
// reg_base.h and i2c_reg.h. The controller signals completion before command
// writeback in one case and sets error and completion together in others.
enum { CTR = 4, SR = 8, FIFO = 0x18, DATA = 0x1c, RAW = 0x20, CLR = 0x24, CMD = 0x58 };
enum { BUSY = 16, COMPLETE = 128, NACK = 1024 };
static struct controller {
    uint32_t regs[32], tx[3], result, done, late_error, rx_count, rx_byte;
    unsigned accesses, stores, reset, queued, cleared, starts, polls, pop, delay, synced;
} dev;
#define REG(offset) dev.regs[(offset) / 4]
#define CHECK(expr, expected) do { assert((expr) == (expected)); assert(!blood_last_trap_code()); } while (0)

static unsigned offset(uint32_t addr)
{
    assert(addr >= 0x60027000 && addr <= 0x60027074 && !(addr & 3));
    ++dev.accesses;
    return addr - 0x60027000;
}

uint32_t esp_blood_load32(uint32_t addr)
{
    const unsigned r = offset(addr);
    if (r == RAW && dev.starts) {
        ++dev.polls;
        if (dev.polls > dev.delay) {
            REG(RAW) |= dev.result;
        }
    }
    if (r == SR && dev.starts) {
        REG(RAW) |= dev.late_error;
        return dev.rx_count << 8;
    }
    if (r >= CMD && dev.starts && (dev.done & (1u << ((r - CMD) / 4)))) {
        return REG(r) | (1u << 31);
    }
    if (r == DATA) {
        assert(dev.starts == 1 && dev.rx_count == 1 && !dev.pop++);
        return dev.rx_byte;
    }
    return REG(r);
}

void esp_blood_store32(uint32_t addr, uint32_t value)
{
    const unsigned r = offset(addr);
    ++dev.stores;
    assert(!dev.starts);
    if (r == FIFO) {
        assert((value & 0x4400) == 0x4000);
        assert((value & 0x3000) == (dev.reset ? 0 : 0x3000));
        ++dev.reset;
    }
    if (r == CLR) {
        REG(RAW) &= ~value;
        ++dev.cleared;
        return;
    }
    if (r == DATA) {
        assert(dev.reset == 2 && dev.queued < 3);
        dev.tx[dev.queued++] = value;
        return;
    }
    if (r == CTR) {
        if (value & 0x800) ++dev.synced;
        if (value & 0x20) {
            assert(dev.synced && dev.cleared && !REG(RAW));
            assert(dev.queued == 3 && REG(CMD) == 0x3000);
            ++dev.starts;
        }
        value &= ~0xc20u; // write triggers
    }
    if (r >= CMD) dev.synced = 0;
    REG(r) = value;
}

static void reset_model(void)
{
    dev = (struct controller){.done = 0x3f, .result = COMPLETE, .rx_count = 1, .rx_byte = 0xa5};
    REG(CTR) = 0x13;
    REG(RAW) = 0x7de4; // all watched flags are stale until cleared
}

static void timing(int rate, int low, int high, int wait, int hold, int sample, int timeout)
{
    reset_model();
    REG(CTR) = 0x3cf;
    CHECK(esp32s3_i2c_init(40000000, rate), 0);
    assert(REG(CTR) == 0x113 && REG(0x54) == (1u << 21) && dev.synced);
    assert(REG(0) == (unsigned)low && REG(0x38) == (unsigned)(high | (wait << 9)));
    assert(REG(0x30) == (unsigned)hold && REG(0x34) == (unsigned)sample);
    for (unsigned r = 0x40; r <= 0x4c; r += 4) assert(REG(r) == (unsigned)low);
    assert(REG(0xc) == (unsigned)(timeout | 32) && REG(0x50) == 0x377);
}

int main(void)
{
    CHECK(esp32s3_i2c_init(80000000, 100000), -1);
    CHECK(esp32s3_i2c_init(40000000, 0), -1);
    CHECK(esp32s3_i2c_read_reg(7, 0, 1), -1);
    CHECK(esp32s3_i2c_read_reg(120, 0, 1), -1);
    CHECK(esp32s3_i2c_read_reg(8, 256, 1), -1);
    CHECK(esp32s3_i2c_write_reg(8, -1, 1, 1), -1);
    CHECK(esp32s3_i2c_write_reg(8, 0, INT32_MAX, 1), -1);
    CHECK(esp32s3_i2c_write_reg(8, 0, -1, 1), -1);
    CHECK(esp32s3_i2c_write_reg(8, 0, 1, 0), -1);
    CHECK(esp32s3_i2c_read_reg(8, 0, 65536), -1);
    assert(!dev.accesses);

    timing(100000, 199, 102, 98, 49, 99, 12);
    timing(400000, 49, 27, 23, 11, 24, 10);
    reset_model();
    REG(SR) = BUSY;
    CHECK(esp32s3_i2c_init(40000000, 100000), -3);
    CHECK(esp32s3_i2c_read_reg(8, 0, 1), -3);
    REG(SR) = REG(CTR) = 0;
    CHECK(esp32s3_i2c_read_reg(8, 0, 1), -7);
    assert(!dev.stores);

    reset_model();
    dev.delay = 2;
    CHECK(esp32s3_i2c_read_reg(0x3c, 0x55, 3), 0xa5);
    assert(dev.pop == 1 && dev.tx[0] == 0x78 && dev.tx[1] == 0x55 && dev.tx[2] == 0x79);
    const uint32_t read_cmd[] = {0x3000, 0x902, 0x3000, 0x901, 0x1c01, 0x1000};
    for (unsigned i = 0; i < 6; ++i) assert(REG(CMD + i * 4) == read_cmd[i]);
    reset_model();
    dev.done = 7;
    dev.rx_count = 0;
    CHECK(esp32s3_i2c_write_reg(119, 255, 0, 1), 0);
    assert(!dev.pop && dev.tx[0] == 0xee && dev.tx[1] == 255 && dev.tx[2] == 0);
    assert(REG(CMD + 4) == 0x903 && REG(CMD + 8) == 0x1000);

    const struct { uint32_t flag; int code; } errors[] = {
        {1u << 5, -5}, {NACK, -4}, {1u << 8, -2}, {1u << 13, -2}, {1u << 14, -2},
        {1u << 2, -6}, {1u << 6, -6}, {1u << 11, -6}, {1u << 12, -6},
    };
    for (unsigned i = 0; i < sizeof errors / sizeof *errors; ++i) {
        reset_model();
        dev.result |= errors[i].flag;
        CHECK(esp32s3_i2c_read_reg(8, 0, 2), errors[i].code);
        assert(!dev.pop);
    }
    reset_model();
    dev.late_error = NACK;
    CHECK(esp32s3_i2c_read_reg(8, 0, 1), -4);
    assert(!dev.pop);
    reset_model();
    dev.rx_count = 0;
    CHECK(esp32s3_i2c_read_reg(8, 0, 1), -6);
    assert(!dev.pop);
    reset_model();
    dev.done &= ~(1u << 3);
    CHECK(esp32s3_i2c_read_reg(8, 0, 4), -2);
    assert(!dev.pop && dev.polls == 4);
    reset_model();
    dev.result = 0;
    CHECK(esp32s3_i2c_write_reg(8, 0, 255, 3), -2);
    assert(!dev.pop && dev.polls == 3);
    puts("ESP32-S3 I2C1 timing, register transfers, faults and bounded waits passed");
}
