# ESP32-S3 ADC1 one-shot sampling

The [Blood driver](../esp-hal/esp32s3/adc.blood) uses the RTC controller to
sample one ADC1 channel at a time. It requires no ESP-IDF library. A
[Watcher probe](#watcher-divider-probe) exercised one uncalibrated input.

## Ownership and setup

Use the driver while awake with the RTC domain available. Serialize all
calls and reserve the SAR hardware, clocks and selected pad. Stop any ULP,
digital continuous sampling, DMA, touch, radio or entropy consumer sharing
these resources. Busy and interrupt checks cannot detect every other owner.

ADC1 channels 0 through 9 map to GPIO1 through GPIO10 in order. **Channel 2
uses GPIO3, a [strapping pin](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/docs/en/api-reference/peripherals/gpio/esp32s3.inc#L40-L43).**
Only select it after boot strap sampling and a board-specific review of
wiring and reset behavior. The HAL never selects a default pin or switches
board power.

Start with the digital driver disconnected and pad holds released. The
pad operation disables RTC output and verifies it before switching to the
RTC mux, then disables input and both pulls. Digital GPIO and matrix
configuration remain untouched. Keep the pad in analog use until the
caller explicitly reconfigures it. Returning it to the digital mux can
reactivate previous routing.

## Calls

All arguments and results are signed 32-bit integers. Call these in order.

| Export | Success |
| --- | --- |
| `esp32s3_adc_init()` | Returns 0 after enabling clocks, releasing reset and configuring the shared SAR hardware for RTC one-shot sampling. |
| `esp32s3_adc_pad(channel)` | Returns 0 after isolating one owned pad. Call once for each required channel. |
| `esp32s3_adc_read(channel, atten, polls)` | Returns a raw 12-bit sample from 0 through 4095. Both endpoints are valid. |

Attenuation codes 0, 1, 2 and 3 select nominal 0, 2.5, 6 and 12 dB
respectively. The driver changes just that channel's field. The polling
budget is 1 through 65,535 iterations, with no guaranteed elapsed time.
A conversion needs a fresh RTC or APB raw event and SENS DONE. The caller
must leave both ADC1 completion interrupts masked.

| Error | Meaning and recovery |
| --- | --- |
| `-1` | Invalid argument. No MMIO access occurred. |
| `-2` | Poll budget exhausted. START has been lowered and completion flags acknowledged. A conversion might still finish later. Wait until idle before retrying. |
| `-3` | Measurement busy or a completion interrupt enabled. Check ownership. A failed init can leave clocks enabled and reset released. |
| `-4` | Configuration missing, pin isolation lost, failed register readback or stale event. Check clocks and ownership before repeating setup. |

Initialization and sampling leave SAR power and clocks enabled. Failures
can leave configuration changes in place. There is no background cleanup,
pad restoration or low-power transition.

## Evidence and limitations

The [ESP32-S3 TRM v1.8](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf)
sections 39.3.4–39.3.6 describe the input map, attenuation and RTC trigger.
The implementation follows the hardware sequence in
[esp-hal ADC](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/analog/adc/s2_s3.rs)
and the [S3 low-level driver](https://github.com/espressif/esp-idf/blob/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/esp_hal_ana_conv/esp32s3/include/hal/adc_ll.h).
Analog trim and reference settings are inherited. This driver performs no
eFuse calibration, internal analog I2C writes or conversion to millivolts.
It provides no battery estimate.

[esp-hal](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/analog/adc/s2_s3.rs#L395-L424)
prepares per-attenuation hardware trim codes. Its
[analog register access](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/src/analog/adc/s2_s3.rs#L230-L240)
configures the ADC reference and initial code over internal I²C. Raw counts
from this Blood driver cannot be assumed to match that setup.

Run `./tests/check-hal.sh host` from the repository root for
[scripted register checks](../tests/hal/adc.c) and
`./tests/check-hal.sh native` for freestanding Xtensa linkage. Actual pad
isolation, event timing, recovery after timeout, signal settling and raw
readings against known inputs still require a verified board.

## Watcher divider probe

The [Watcher BSP](../boards/sensecap-watcher/battery.blood) reserves ADC1
channel 2 after boot and uses attenuation code 3. A 2026-12-30 RAM probe
(`rec1`, image SHA-256
`29e7058f9bf6578544882da31646ab0c45f3beccc171da72fd218ac8da175818`)
swept all four codes on one SenseCAP Watcher, ESP32-S3 v0.2, PCB revision
unknown. The medians of three consecutive samples at code 3 were 1943,
3053 and 1943 counts as the divider switched off, on and off. With the
divider on, the [vendor attenuation](https://github.com/Seeed-Studio/SenseCAP-Watcher-Firmware/blob/8e37f7ccd3d836bb99f483e0f6e74e8252406644/components/sensecap-watcher/include/sensecap-watcher.h#L58-L61)
of 1 clipped at 4095 in all three samples.

The probe demonstrated a response to switching the divider on this unit.
It had no calibrated input or reference measurement. Do not treat the
off-state reading as a zero correction or infer battery voltage, cell
presence or state of charge from these counts.
