# ESP32-S3 I²C register transfers

The [Blood driver](../esp-hal/esp32s3/i2c.blood) owns I2C1 exclusively
for a polled, single-master bus. It transfers one byte at an eight-bit
register index. Use unshifted seven-bit addresses 0x08–0x77. The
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

All arguments and results are signed 32-bit integers. Pass a poll budget
of 1–65535 iterations. Each iteration checks raw status and may inspect
command completion and recheck errors. The budget does not represent time.

- `esp32s3_i2c_write_reg(address, reg, value, budget)` queues START,
  address+W, register, data and STOP. It expects ACK for each byte and
  returns 0 on success.
- `esp32s3_i2c_read_reg(address, reg, budget)` queues START, address+W,
  register, repeated START, address+R, one byte with master NACK, then STOP.
  It returns the byte in 0–255. The direction change follows the
  [esp-hal transaction contract](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/i2c/master/mod.rs#L1221-L1231).

| Result | Meaning |
| --- | --- |
| −1 | Invalid argument, rejected before register access |
| −2 | Hardware timeout or polling budget exhausted |
| −3 | Bus already busy |
| −4 | Controller observed NACK during a checked write |
| −5 | Arbitration-lost flag observed |
| −6 | FIFO fault or unexpected receive count |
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

The [host model](../tests/hal/i2c.c) checks both timing profiles, command
and FIFO contents, rejected arguments, late faults, missing command
writeback and the polling limit. No board or physical bus has been tested.
