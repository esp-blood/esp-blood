# ESP32-S3 digital GPIO initialization

[The Blood driver](../esp-hal/esp32s3/gpio_init.blood) configures one
awake, exclusively owned digital pad. It supports input, push-pull output
and open-drain output on both GPIO banks. No board has been tested.

## Contract

| Export | Effect |
| --- | --- |
| `esp32s3_gpio_input(pin, pull)` | Disable output, clear open-drain mode and enable input. |
| `esp32s3_gpio_output(pin, initial, open_drain, pull)` | Preload the output latch and then enable output. Enable input for open drain only. |

The Blood functions are `gpio_input` and `gpio_output`. All arguments and
results are signed 32-bit integers. Pull values are 0 for neither resistor,
1 for pull-up and 2 for pull-down. Initial levels are 0 or 1. Use
`open_drain = 0` for push-pull or `1` for open drain. In open-drain mode
a level of 1 releases the line. The circuit needs an appropriate bias to
read high. A successful call returns 0 after issuing writes. Invalid
arguments return −1 before any register access.

The initializer accepts only GPIO1–2, 4–14, 17–18, 21 and 38. This is a
conservative subset of the [raw GPIO operations](gpio.md). It excludes
strapping, flash and PSRAM, USB, JTAG, UART0, crystal and differential
clock pins using the [ESP32-S3 GPIO notes](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/docs/en/api-reference/peripherals/gpio/esp32s3.inc#L251-L254)
and [esp-hal pin metadata](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-metadata/devices/esp32s3/gpio.toml#L7-L52).
The list does not establish availability on a board.

Before calling, check the schematic and obtain exclusive ownership.
Quiesce any previous peripheral and disconnect its signals. The board
must already have released pad holds and selected the
[digital domain](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_gpio/esp32s3/include/hal/rtc_io_ll.h#L68-L90).
Keep concurrent code and interrupt handlers from changing the same pad.
A reconfiguration can leave the line briefly undriven. External bias and
the attached circuit determine its level during that interval.

## Sequence and tests

The driver clears the selected output enable bit with a write-one-to-clear
operation. It routes signal 256 to the pad with software output enable and
clears both inversion flags. It then updates the open-drain bit and
[IO_MUX function, pull and input fields](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/soc/esp32s3/register/soc/io_mux_reg.h#L41-L70).
The driver preserves unrelated fields, including drive strength, sleep
settings, input filtering and interrupt configuration. Like
[esp-hal Output::new](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/gpio/mod.rs#L672-L680),
it writes the requested initial level before enabling an output.

The [host test](../tests/hal/gpio_init.c) checks every register access for
all 17 candidate pins, three pull choices, two register starting patterns,
one input mode and four output combinations. It also checks that rejected
arguments produce no reads or writes. Target compilation and linker
inspection cannot establish voltage levels, transition timing or loopback.
