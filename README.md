<p align="center">
  <img src="docs/assets/esp-blood.png" width="88" height="88" alt="esp-blood circuit drop">
</p>
<h1 align="center">esp-blood</h1>
<p align="center"><strong>Blood for ESP32 · Bare-metal ESP32-S3 and ESP-IDF applications</strong></p>
<p align="center">
  <a href="docs/standalone.md">Boot in QEMU</a> ·
  <a href="docs/build.md">ESP-IDF</a> ·
  <a href="docs/hal.md">Native HAL</a> ·
  <a href="docs/watcher.md">Watcher BSP</a> ·
  <a href="https://github.com/esp-blood/demos">Demos</a> ·
  <a href="docs/architecture.md">Architecture</a> ·
  <a href="docs/roadmap.md">Roadmap</a> ·
  <a href="README.zh_CN.md">简体中文</a>
</p>

**esp-blood** is an experimental SDK for using the [Blood programming language](https://github.com/anomalyco/blood)
on Espressif microcontrollers. Boot a Blood program on a SenseCAP Watcher or an emulated ESP32-S3
without ESP-IDF, or link a Blood library into an existing
[ESP-IDF](https://github.com/espressif/esp-idf) application with FreeRTOS.

> **Private preview.** The standalone target is ESP32-S3 CPU0 (Xtensa).
> Hardware qualification is pending. Other chips are [planned](docs/parity.md).

## Boot a Blood program without ESP-IDF

[Prepare standalone tools](docs/standalone.md) on Apple Silicon macOS, then
run the [PAC](docs/pac.md) checks and [startup suite](docs/rt.md).

```bash
python3 tests/check-pac.py
python3 tests/check-rt.py
python3 tests/check-watcher-image.py
```

QEMU starts at the ESP32-S3 ROM. It loads [esp-rt](esp-rt/esp32s3) and
the [Blood entry](tests/rt/hello/main.blood) from virtual flash. The test
checks the UART line `ESP-BLOOD S3 OK` and CPU0's final program counter.
The sample image targets virtual flash offset zero. Writing it to a board
would replace the bootloader. Keep it in QEMU.

## Native services and SenseCAP Watcher

[esp-println](docs/esp-println.md) formats UART0 output.
[esp-alloc](docs/esp-alloc.md) manages a caller-owned DRAM arena.
[esp-rtos](docs/esp-rtos.md) schedules up to eight cooperative tasks on CPU0.
[esp-backtrace](docs/esp-backtrace.md) decodes captured fault frames offline.
Run the [integration checks](docs/standalone.md#native-packages) with the host
and standalone toolchains.

```bash
python3 tests/check-packages.py host
python3 tests/check-packages.py esp32s3
python3 tests/esp-backtrace/check.py
```

The [Watcher BSP](docs/watcher.md) connects I2C0, the PCA9535 expander,
button, wheel, PWM backlight and [SPI3 display](docs/watcher-panel.md).
The host simulates registers. The QEMU board probe tests wheel decoding and
UART output. Panel startup requires a separate, pinned local data source.
The [Watcher image profile](docs/watcher-flash.md) targets one ESP32-S3
v0.2 with 32 MiB flash. The [native demo](https://github.com/esp-blood/demos/blob/main/docs/native.md)
booted from flash, drew the UI and responded to the wheel and button on that
unit. I2C1 polls the [touch controller](docs/watcher.md#capacitive-touch).
The BSP also supports [power monitoring and hold](docs/watcher.md#battery-and-system-power),
[low-volume playback](docs/watcher-audio.md) and an explicit
[microphone level check](docs/watcher-mic.md). The PCB revision is unknown.

The [hardware record](https://github.com/esp-blood/demos/blob/3d6bbf34eb03aa5d06311b11f387ee7437bec96d/docs/watcher-validation.md) covers
battery operation, the two-note cue and batched RGB565 draws. Separate
RAM tests checked the full 8 MiB PSRAM window, microphone levels and two
cooperative tasks. See the [qualification checklist](docs/qualification.md)
for the remaining work.

## Try a callback without hardware

On an Apple Silicon Mac, [prepare Blood 0.0.27 and a C compiler](docs/build.md#prepare-a-clean-cache).
Run this from the SDK root.

```bash
./tests/check-sdk.sh host
```

The [ABI test](tests/abi) calls an exported Blood function from C.
Blood calls back into C through the `Echo` service and returns the result.
This tests both directions of the interface without ESP-IDF or a board.

```blood
extern service Echo {
    fn send(value: i32) -> i32 = "sdk_echo"
}

@export("roundtrip_echo")
pub fn echo(value: i32) -> i32 needs { Echo } {
    Echo.send(value)
}
```

## Build an ESP32-S3 library

[Install the target tools](docs/build.md) first. The bootstrap uses a pinned
experimental compiler fork. The target build uses Espressif LLVM and
the Xtensa tools supplied by ESP-IDF 6.0.2.

```bash
./tools/bootstrap-compiler.sh
source "$HOME/Library/Caches/esp-blood-dev/idf/env.sh"
./tests/check-sdk.sh esp32s3
out=$(mktemp -d)
./tools/build-library.sh esp32s3 roundtrip tests/abi "$out"
```

You get `libroundtrip.a` and `roundtrip.h` in the same directory.
The [CMake helper](esp-idf/blood.cmake) links both to your IDF component.
See [the complete integration](docs/build.md#link-an-idf-component) for the
required callback and directory layout.

## Native ESP32-S3 HAL

The [HAL](docs/hal.md) implements 76 entry points in Blood. Two small
Xtensa assembly functions perform the actual register loads and stores.

| Peripheral | Current scope |
| --- | --- |
| [GPIO](docs/gpio-init.md) | Digital inputs, pulls, push-pull and open-drain outputs on 17 default and 9 opt-in pads |
| [Timer](docs/timer.md) | TIMG1/T1, 54-bit capture and elapsed ticks across a low-word wrap |
| [I²C](docs/i2c.md) | I2C0 register access and I2C1 at 100 or 400 kHz, read up to 32 bytes or write up to 30 per register transaction |
| [SPI](docs/spi.md) | SPI2 mode 0, 1 MHz, full-duplex, 1 to 64 bytes per CS0 assertion |
| [SPI DMA](docs/spi-dma.md) | SPI2 full-duplex, 4 to 4,092 bytes of aligned internal DRAM |
| [QSPI](docs/qspi.md) | SPI3 single or quad writes and repeated RGB565 fills |
| [I²S](docs/i2s.md) | I2S0 transmit, 16 kHz, 16-bit stereo and a bounded RX level check |
| [PSRAM](docs/psram-map.md) | 8 MiB octal AP memory on one S3 profile, SPI1 probe and CPU0 cache mapping |
| [ADC](docs/adc.md) | ADC1 channels 0–9, raw 12-bit one-shot samples |
| [RMT](docs/rmt.md) | TX0 sends up to 47 pulse pairs |
| [UART](docs/uart.md) | UART0 polling, RX, TX, drain and optional 115200 8N1 initialization |
| [PWM](docs/pwm.md) | 8 LEDC channels, 4 timers and 10-bit duty |
| [DMA](docs/dma.md) | GDMA pair 0, aligned internal DRAM copies of 4 to 4,092 bytes |

With the [toolchains on PATH](docs/hal.md#build-and-check), run the host
tests, check both link profiles, then build a native archive.

```bash
./tests/check-hal.sh host
./tests/check-hal.sh esp32s3
./tests/check-hal.sh native
out=$(mktemp -d)
./tools/build-hal.sh esp32s3 "$out" --native
```

The [Blood-only client](tests/hal/client/probe.blood) links through the HAL
to the GPIO register read with no IDF or libc symbols. The
[native profile](docs/native-hal.md) applies to allocation-free calls.
The application must reserve pins and peripherals for exclusive use.
Serialize SPI DMA, I²S and memory copies because they share GDMA OUT0.
The demos keep a separate ESP-IDF build for comparison.

## Find the right repository

| Repository | What belongs there |
| --- | --- |
| [esp-blood](https://github.com/esp-blood/esp-blood) | Compiler setup, esp-pac, esp-rt, native HAL, services, BSP, CMake integration and tests |
| [demos](https://github.com/esp-blood/demos) | Applications, board inputs, firmware checks, and physical test records |

Start with the [SenseCAP Watcher demo](https://github.com/esp-blood/demos/tree/main/examples/watcher-native)
to see Blood run the display, input loop, and brightness control through hardware services.
The [coverage map](docs/parity.md) tracks the wider ESP family and the
[esp-rs](https://github.com/esp-rs) capabilities that inform this independent project.

[Contributing](CONTRIBUTING.md) · [Private development terms](LICENSE.md) · [License review](docs/licensing.md)

The proposed public license for eligible original work is MIT OR Apache-2.0,
pending review and owner approval.
