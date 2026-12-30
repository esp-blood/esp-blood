# Native ESP32-S3 SPI2 master

The [Blood driver](../esp-hal/esp32s3/spi.blood) exchanges **one byte per
hardware CS0 assertion**. It uses separate MOSI and MISO lines in full
duplex, MSB first, mode 0. The target rate is 1 MHz from the 40 MHz
crystal. CS0 is active low with one clock of setup and one clock of hold.
Choose a device compatible with these timings. This interface cannot keep
CS asserted across multiple calls.

## Before use

1. Reserve SPI2 and four suitable, distinct pins. Check the board schematic,
   boot functions, signal levels and timing. Keep the device deselected
   during setup. Never take SPI2 from a display driver or another owner.
2. [Prepare the pads](matrix.md) under GPIO control. Keep CS high with
   external bias at startup. Configure CS high, SCLK low and MOSI high
   as push-pull outputs. Configure MISO as an input. Check every result.
3. Enable the SPI2 bus clock and pulse the controller reset with
   `esp32s3_spi_enable()` under the shared clock/reset lock. Keep the clock
   running and serialize every call. This driver never accesses SPI0 or SPI1.
4. Call `esp32s3_spi_init(polls)` once and check for zero. Then connect the
   [SPI2 signals](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_gpspi/esp32s3/spi_periph.c#L36-L68)
   with `esp32s3_spi_route(sclk, mosi, miso, cs)`. Require success before any
   transfer. The driver relies on the caller to maintain this configuration.

## Transfers and errors

`esp32s3_spi_transfer(value, polls)` takes a byte in 0–255 and returns
the simultaneous receive byte in 0–255. Both functions use signed 32-bit
parameters and results. Each wait accepts 1–65,535 polling iterations.
Each iteration reads status. Elapsed time depends on the clock. Initialization
waits for UPDATE. A transfer can spend the budget twice, first on UPDATE
and then waiting for completion and idle.

| Result | Meaning |
| --- | --- |
| −1 | Invalid byte or poll budget. No register access. |
| −2 | Wait exhausted. An operation may still be active. |
| −3 | USR or UPDATE already active at entry. No register writes. |
| −4 | Master TX FIFO underrun or RX FIFO overflow. The received byte is discarded. |

A timeout does not cancel a transaction or guarantee CS release. On timeout
or a FIFO fault, stop issuing transfers and check idle and chip select before
resetting the controller and repeating setup. Follow the device's own recovery
procedure. Do not assume that a failed transfer had no external effect.

## Evidence

The [S3 clock tree](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/soc/esp32s3/include/soc/clk_tree_defs.h#L356-L365)
and [clock fields](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/soc/esp32s3/register/soc/spi_reg.h#L160-L195)
give a divisor of 1 × 40 and a high period of 20 source clocks.
The [esp-hal transfer sequence](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/spi/master/low_level/mod.rs#L839-L862)
and [Espressif low-level routines](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_gpspi/esp32s3/include/hal/spi_ll.h#L280-L311)
inform synchronization and phase selection. Blood clears only stale completion
and FIFO fault flags before launch. It reads the latched status after the
command register and accepts data only when idle, done and fault-free.

The [host test](../tests/hal/spi.c) checks ordered reads and writes,
invalid parameters, occupied hardware, timeouts, late faults and receive
byte extraction. Real loopback, wire timing and recovery remain unverified.
