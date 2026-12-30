<p align="center">
  <img src="docs/assets/esp-blood.png" width="88" height="88" alt="esp-blood circuit drop">
</p>
<h1 align="center">esp-blood</h1>
<p align="center"><strong>Blood for ESP32 · Native peripherals and ESP-IDF applications</strong></p>
<p align="center">
  <a href="docs/build.md">Get started</a> ·
  <a href="docs/hal.md">Native HAL</a> ·
  <a href="https://github.com/esp-blood/demos">Demos</a> ·
  <a href="docs/architecture.md">Architecture</a> ·
  <a href="docs/roadmap.md">Roadmap</a> ·
  <a href="README.zh_CN.md">简体中文</a>
</p>

**esp-blood** is an experimental SDK for using the [Blood programming language](https://github.com/anomalyco/blood)
on Espressif microcontrollers. It builds a static library and matching C header
from a Blood package. Your [ESP-IDF](https://github.com/espressif/esp-idf)
application keeps its drivers, FreeRTOS tasks, and build system.

> **Private preview.** The first cross-compilation target is ESP32-S3 (Xtensa).
> Device testing is pending. Other chips and bare-metal support are [planned](docs/parity.md).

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

The [HAL](docs/hal.md) implements 19 entry points in Blood. Two small
Xtensa assembly functions perform the actual register loads and stores.

| Peripheral | Current scope |
| --- | --- |
| [GPIO](docs/gpio-init.md) | Digital inputs, pulls, push-pull and open-drain outputs on 17 candidate pads |
| [Timer](docs/timer.md) | TIMG1/T1, 54-bit capture and elapsed ticks across a low-word wrap |
| [I²C](docs/i2c.md) | I2C1 single-byte register transfers at 100 or 400 kHz |
| [SPI](docs/spi.md) | SPI2 mode 0, 1 MHz, full-duplex, one byte per CS0 assertion |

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
Board startup, pin ownership and hardware qualification remain separate.
Firmware for the Watcher demo still uses ESP-IDF.

## Find the right repository

| Repository | What belongs there |
| --- | --- |
| [esp-blood](https://github.com/esp-blood/esp-blood) | Compiler setup, native HAL, static libraries, CMake integration, and ABI tests |
| [demos](https://github.com/esp-blood/demos) | Applications, board inputs, firmware checks, and physical test records |

Start with the [SenseCAP Watcher demo](https://github.com/esp-blood/demos/tree/main/examples/watcher)
to see Blood run the display, input loop, and brightness control through hardware services.
The [coverage map](docs/parity.md) tracks the wider ESP family and the
[esp-rs](https://github.com/esp-rs) capabilities that inform this independent project.

[Contributing](CONTRIBUTING.md) · [Private development terms](LICENSE.md) · [License review](docs/licensing.md)

The proposed public license for eligible original work is MIT OR Apache-2.0,
pending review and owner approval.
