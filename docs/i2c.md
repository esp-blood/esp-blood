# ESP32-S3 I²C register transfers

The [Blood driver](../esp-hal/esp32s3/i2c.blood) owns I2C1 exclusively
for a polled, single-master bus. A transaction reads 1–32 bytes or writes
1–30 data bytes at an eight-bit register index. Verify that the target
supports the intended burst and register order. Use unshifted seven-bit
addresses 0x08–0x77. The
[reserved address groups](https://www.nxp.com/docs/en/user-guide/UM10204.pdf#page=16)
are excluded.

## Bring-up

1. Verify the board wiring, external pull-ups, voltage and allowed clock
   rate. Claim the idle controller and both pins. Never share them with
   another driver, interrupt handler or concurrent task. Prepare both pads
   for [bidirectional open drain](matrix.md) with
   `esp32s3_gpio_output(pin, 1, 1, 0)`. Require both calls to succeed.
2. Call `esp32s3_i2c_enable()` under exclusive clock/reset control. It
   pulses the peripheral reset. Keep the gate open and interrupts disabled.
3. Call `esp32s3_i2c_init(40000000, bus_hz)` with the actual XTAL frequency
   and a requested rate of 100000 or 400000 Hz. A successful call returns 0.
4. Call `esp32s3_i2c_route(scl, sda)` to connect the prepared open-drain pads. Check each result before proceeding. Verify both
   lines are released and the bus is idle before the first transfer.

The [S3 timing equations](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_i2c/esp32s3/include/hal/i2c_ll.h#L102-L125)
and [register encodings](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_i2c/esp32s3/include/hal/i2c_ll.h#L189-L210)
give these values for a 40 MHz XTAL with a divide-by-one clock.
[esp-hal v3 timing](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/i2c/master/low_level/v3.rs#L7-L71)
also leaves the high period and wait-high fields unadjusted.

| Requested bus rate | SCL low | High | Wait high | SDA hold | Sample | Setup and hold | Timeout exponent |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 100 kHz | 199 | 102 | 98 | 49 | 99 | 199 | 12 |
| 400 kHz | 49 | 27 | 23 | 11 | 24 | 49 | 10 |

These are programmed fields. Rise times, actual frequency and compatibility
with a clock-stretching target require measurements. The hardware timeout
is enabled independently of the software budget.

## Transactions

Only the packed write word is unsigned. All other arguments and results
are signed 32-bit integers. Pass a poll budget
of 1–65535 iterations. Each iteration checks raw status and may inspect
command completion and recheck errors. The budget does not represent time.

- `esp32s3_i2c_write_reg(address, reg, value, budget)` queues START,
  address+W, register, data and STOP. It expects ACK for each byte and
  returns 0 on success.
- `esp32s3_i2c_read_reg(address, reg, budget)` queues START, address+W,
  register, repeated START, address+R, one byte with master NACK, then STOP.
  It returns the byte in 0–255. The direction change follows the
  [esp-hal transaction contract](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/i2c/master/mod.rs#L1221-L1231).

## Bursts

Keep exclusive control of I2C1 throughout the following sequences. Starting
a new transaction resets both FIFOs and discards staged or unread bytes.
Stop at the first error. The caller tracks how many bytes remain.

### Read

1. Call `esp32s3_i2c_read_burst(address, reg, count, budget)` with a count
   of 1–32. It returns 0 after STOP and an exact receive count. The
   controller uses a repeated START, ACKs the first `count - 1` bytes
   and NACKs the last byte.
2. Call `esp32s3_i2c_read_byte()` once per byte. Each call returns the
   next value in 0–255 without starting a new transfer. An empty FIFO
   returns −6. Never drain a failed burst.

### Write

1. Call `esp32s3_i2c_write_begin(address, reg, count)` with a payload
   of 1–30 bytes. The address and register occupy two TX slots.
2. Call `esp32s3_i2c_write_push(word, count)` for each group of 1–4 bytes.
   It queues the low bytes of a `u32` in order, least significant byte
   first. For example, `esp32s3_i2c_write_push(0x00332211, 3)` queues
   `11 22 33` in hexadecimal. A group that exceeds the remaining space
   returns −6 and queues nothing.
3. Call `esp32s3_i2c_write_commit(budget)`. Only this call starts the
   transaction. A partial payload returns −6 without starting the bus.
   The controller checks ACK on every byte and sends one STOP.

Each write call returns 0 on success. The command registers and TX FIFO
hold all staged state. The driver retains no memory pointers.

The [ESP32-S3 TRM v1.8](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf#page=993)
sections 27.4.9, 27.4.10 and 27.5.5 specify the commands, two 32-byte
FIFOs and read ACK sequence. The SR field descriptions reverse the
directions of RX and TX. The driver uses the named bit positions and
the [vendor FIFO accessors](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_i2c/esp32s3/include/hal/i2c_ll.h#L609-L625).
Confirm the counts on silicon before deployment.

## Errors

| Result | Meaning |
| --- | --- |
| −1 | Invalid argument, rejected before register access |
| −2 | Hardware timeout or polling budget exhausted |
| −3 | Bus already busy |
| −4 | Controller observed NACK during a checked write |
| −5 | Arbitration-lost flag observed |
| −6 | FIFO fault, invalid staging sequence, or unexpected byte count |
| −7 | Controller mode does not match initialization |

The [vendor master setup](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_i2c/i2c_hal.c#L40-L52)
disables arbitration detection in this single-master configuration.
A reported −5 is a defensive check. The driver checks NACK via
[the vendor event flags](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_i2c/esp32s3/include/hal/i2c_ll.h#L1077-L1093).
The S3 register header and esp-hal interpret the separate RESP_REC bit
differently, so this driver does not infer success from its polarity.

An error can leave a transaction in flight or a register partially updated.
Do not retry blindly. Re-establish physical bus idle and reset and initialize
the controller before reuse. This driver does not pulse a stuck bus or
assume the FSM reset bit alone can recover it.

## Verification

The [host model](../tests/hal/i2c.c) checks both timing profiles and
every supported burst length. It covers repeated START, final NACK,
byte order, rejected arguments, incomplete writes, empty reads,
late faults, missing STOP writeback and the polling limit. No board or
physical bus has been tested.
