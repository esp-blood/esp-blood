#ifdef NDEBUG
#error SPI tests require assertions enabled
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "esp32s3_hal.h"

// ESP-IDF v6.0.2 components/soc/esp32s3/register/soc/{reg_base,spi_reg}.h.
// The script requires the exact sequence, including reads and write-only pulses.
enum {
    CMD = 0x60024000, CTRL = 0x60024008, CLOCK = 0x6002400c,
    USER = 0x60024010, USER1 = 0x60024014, USER2 = 0x60024018,
    LEN = 0x6002401c, MISC = 0x60024020,
    DMA = 0x60024030, ENABLE = 0x60024034, CLEAR = 0x60024038, RAW = 0x6002403c,
    DATA = 0x60024098, SLAVE = 0x600240e0, GATE = 0x600240e8,
    UPDATE = 1 << 23, USR = 1 << 24, DONE = 1 << 12, RX_ERR = 1 << 17, TX_ERR = 1 << 18
};

typedef struct {
    char operation;
    uint32_t address, value;
} access_t;

static access_t trace[32];
static unsigned used, cursor;

static void expect(char operation, uint32_t address, uint32_t value)
{
    assert(used < sizeof trace / sizeof trace[0]);
    trace[used++] = (access_t){operation, address, value};
}

uint32_t esp_blood_load32(uint32_t address)
{
    assert(cursor < used);
    const access_t step = trace[cursor++];
    assert(step.operation == 'r' && step.address == address);
    return step.value;
}

void esp_blood_store32(uint32_t address, uint32_t value)
{
    assert(cursor < used);
    const access_t step = trace[cursor++];
    assert(step.operation == 'w' && step.address == address && step.value == value);
}

static void result(int32_t actual, int32_t expected)
{
    assert(blood_last_trap_code() == 0);
    assert(actual == expected && cursor == used);
    used = cursor = 0;
}

static void init_sequence(void)
{
    expect('r', CMD, 0);
    expect('w', GATE, 3);
    expect('w', SLAVE, 0);
    expect('w', ENABLE, 0);
    expect('w', DMA, (1u << 30) | (1u << 29));
    expect('w', DMA, 0);
    expect('w', CTRL, 15u << 18);
    expect('w', CLOCK, (39u << 12) | (19u << 6) | 39u);
    expect('w', MISC, 0x3e);
    expect('w', USER1, (1u << 22) | (1u << 16));
    expect('w', USER2, 1u << 27);
    expect('w', USER, (1u << 28) | (1u << 27) | (1u << 7) | (1u << 6) | 1u);
    expect('w', LEN, 7);
    expect('w', CMD, UPDATE);
}

static void send(uint32_t data)
{
    expect('r', CMD, 0);
    expect('w', CLEAR, TX_ERR | RX_ERR | DONE);
    expect('w', DATA, data);
    expect('w', CMD, UPDATE);
}

int main(void)
{
    const int32_t bad[] = {INT32_MIN, -1, 0, 65536, INT32_MAX};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
        result(esp32s3_spi_init(bad[i]), -1);
        result(esp32s3_spi_transfer(0, bad[i]), -1);
    }
    result(esp32s3_spi_transfer(-1, 1), -1);
    result(esp32s3_spi_transfer(256, 1), -1);
    expect('r', CMD, USR);
    result(esp32s3_spi_init(1), -3);
    expect('r', CMD, UPDATE);
    result(esp32s3_spi_transfer(0, 1), -3);

    init_sequence();
    expect('r', CMD, UPDATE);
    result(esp32s3_spi_init(1), -2);
    init_sequence();
    expect('r', CMD, UPDATE);
    expect('r', CMD, 0);
    result(esp32s3_spi_init(2), 0);

    // A stuck update never starts a transfer. A stalled transfer never reads data.
    send(0x53);
    expect('r', CMD, UPDATE);
    result(esp32s3_spi_transfer(0x53, 1), -2);
    send(0x19);
    expect('r', CMD, 0);
    expect('w', CMD, USR);
    expect('r', CMD, USR);
    expect('r', RAW, 0);
    expect('r', CMD, 0);
    expect('r', RAW, 0);
    result(esp32s3_spi_transfer(0x19, 2), -2);

    // Hardware faults win even when TRANS_DONE is in the same snapshot.
    for (int error = RX_ERR; error <= TX_ERR; error <<= 1) {
        send(0x42);
        expect('r', CMD, 0);
        expect('w', CMD, USR);
        expect('r', CMD, 0);
        expect('r', RAW, DONE | error);
        result(esp32s3_spi_transfer(0x42, 1), -4);
    }

    // A late fault after DONE but before idle must still block the data read.
    send(0x55);
    expect('r', CMD, 0);
    expect('w', CMD, USR);
    expect('r', CMD, USR);
    expect('r', RAW, DONE);
    expect('r', CMD, 0);
    expect('r', RAW, DONE | TX_ERR);
    result(esp32s3_spi_transfer(0x55, 2), -4);

    send(0xff);
    expect('r', CMD, UPDATE);
    expect('r', CMD, 0);
    expect('w', CMD, USR);
    expect('r', CMD, USR);
    expect('r', RAW, DONE);
    expect('r', CMD, 0);
    expect('r', RAW, DONE);
    expect('r', DATA, 0xa5a5a500);
    result(esp32s3_spi_transfer(0xff, 2), 0);

    send(0);
    expect('r', CMD, 0);
    expect('w', CMD, USR);
    expect('r', CMD, 0);
    expect('r', RAW, DONE);
    expect('r', DATA, 0x5aff);
    result(esp32s3_spi_transfer(0, 65535), 255);
    puts("SPI2 initialization, mode 0 exchange, timeouts and FIFO errors passed");
}
