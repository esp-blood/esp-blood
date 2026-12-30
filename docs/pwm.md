# ESP32-S3 LEDC PWM

The [Blood driver](../esp-hal/esp32s3/pwm.blood) drives one active-high
output with low-speed timer 0 and channel 0. Reserve the entire LEDC
before use. Start pulses its module reset and selects the shared 40 MHz
crystal clock. Other channels lose their configuration. Serialize
[clock and reset](gates.md) writes, PWM calls, and pad changes across
cores and interrupts. The driver cannot detect a BSP owner.

## Operations

| Export | Effect |
| --- | --- |
| `esp32s3_pwm_start(hz, duty)` | Reset the idle controller, program the timer, and request an initial duty. |
| `esp32s3_pwm_route(pin)` | Connect the running channel to a prepared push-pull output. |
| `esp32s3_pwm_duty(duty)` | Request a new duty after the channel signals completion of the previous update. |
| `esp32s3_pwm_stop()` | Disable channel output and request idle low, even with a duty update pending. The timer and matrix remain configured. |

All arguments and results use signed 32-bit integers. Frequency requests
range from 39 to 39,062 Hz. For the fixed 10-bit period, the divider field
is `round(10000000 / hz)`. The nominal frequency equals 10,000,000 Hz
divided by that field. Duty ranges from 0 to 1,024 ticks inclusive.
For example, `esp32s3_pwm_start(1000, 512)` requests 1 kHz at 50% duty.
The 10-bit period allows a full-on output below the
[maximum-resolution restriction](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/docs/en/api-reference/peripherals/ledc.rst#L288-L295).

For a verified free pad, call [`esp32s3_gpio_output(pin, 0, 0, 0)`](gpio-init.md)
before start. Route the pad only after start succeeds. Each matrix route
persists independently. After stop, return the pad to GPIO control before
a restart or handoff. The driver provides no glitch-free transition guarantee.

## Results

- `0` means the driver issued the request. The waveform can change on a later PWM cycle.
- `-1` means an invalid frequency, duty, or pad. The driver skips register access.
- `-3` on start means channel 0 output is already enabled or a clock or reset check failed.
  A failed check can leave hardware partly configured. Check the controller before reuse.
- `-3` on route, duty, or stop means the active timer and channel configuration is missing.
  Duty also returns `-3` while the previous update is pending. Limit retries at the caller.
  The driver owns the raw channel 0 completion flag and never enables an interrupt.

The implementation follows [esp-hal channel updates](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/ledc/low_level/v2.rs)
and the [ESP32-S3 clock selector](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_ledc/esp32s3/include/hal/ledc_ll.h#L132-L143).
The [host test](../tests/hal/pwm.c) simulates register effects and completion.
On hardware, measure period, duty at both endpoints and midscale, completion
timing, idle level, and transitions with an oscilloscope.
