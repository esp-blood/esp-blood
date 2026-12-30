<h1 align="center">esp-blood</h1>
<p align="center"><strong>Write ESP32-S3 firmware in Blood</strong></p>
<p align="center">
  <a href="#run-your-first-program">Quick start</a> ·
  <a href="versions.lock">Compatible revisions</a> ·
  <a href="RELEASE_NOTES.md">Release notes</a> ·
  <a href="README.zh_CN.md">简体中文</a>
</p>

Build a bare-metal [Blood](https://github.com/anomalyco/blood) program that
boots from the ESP32-S3 ROM, or link a Blood library into an existing
ESP-IDF component. This repository lists the six projects and pins the
commits that work together.

> **v0.1.0-alpha · Source only**
> The standalone runtime uses one Xtensa core (CPU0). The toolchain setup
> runs on a Mac with Apple silicon. APIs and image formats may change.

## Run your first program

The [console example](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/tests/rt/hello/main.blood)
runs in QEMU without a board or ESP-IDF. You only need the SDK and the
command-line tools. Start in an empty directory with Git, Bash, Xcode
Command Line Tools and Homebrew.

```bash
set -eo pipefail
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-hal.git
git clone --branch v0.1.0-alpha https://github.com/esp-blood/esp-tools.git
cd esp-hal
test "$(git -C ../esp-tools rev-parse HEAD)" = "$(cat tools.rev)"
```

From `esp-hal`, follow the [SDK setup and QEMU guide](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/README.md#boot-a-console-program-in-qemu).
The first install downloads the host compiler and Espressif tools and
builds the Xtensa compiler. Allow several GB of free space.

A successful boot prints `ESP-BLOOD S3 OK` on virtual UART0. The test also
checks that CPU0 stops at `__returned`. **Keep this image in QEMU.**
Writing it at offset zero on a device would overwrite the bootloader.

## Choose a repository

| Goal | Repository | What you'll find |
| --- | --- | --- |
| Build and run a firmware image | [esp-tools](https://github.com/esp-blood/esp-tools) | The `esp` command for builds, image verification and QEMU |
| Write bare-metal code | [esp-hal](https://github.com/esp-blood/esp-hal) | ROM startup, peripheral APIs, memory allocation, tasks and backtraces |
| Check register addresses and masks | [esp-pacs](https://github.com/esp-blood/esp-pacs) | ESP32-S3 register maps, a generator and upstream comparisons |
| Use Blood with ESP-IDF | [esp-idf](https://github.com/esp-blood/esp-idf) | A CMake adapter for a Blood static library and its header |
| Reuse SenseCAP Watcher drivers | [esp-bsp](https://github.com/esp-blood/esp-bsp) | Display, touch, audio, power and board-specific image settings |
| Explore a complete application | [demos](https://github.com/esp-blood/demos) | The Watcher demo, RAM diagnostics and hardware test records |

See the SDK [architecture](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/architecture.md),
[API coverage](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/parity.md)
and [roadmap](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/docs/roadmap.md)
for the current scope and planned work.

## Reproduce a compatible set

[versions.lock](versions.lock) records a full Git commit for each component.
To check the whole release, continue from `esp-hal` in the same shell after
the QEMU guide. Clone this index and the four remaining projects alongside
the SDK and tools.

```bash
cd ..
for repo in esp-blood esp-pacs esp-idf esp-bsp demos; do
  git clone --branch v0.1.0-alpha "https://github.com/esp-blood/$repo.git"
done
cd esp-blood
esp run .github/check
esp run .github/check --workspace ..
```

Both checks run offline with Bash and host Blood 0.0.27. The first checks
the two READMEs and lock format. The second reads committed Git objects
to verify all six revisions, their dependency pins and the SHA-256 digest
of the register snapshot. It leaves the working trees untouched.

## Project

esp-blood is independent of Espressif and [esp-rs](https://github.com/esp-rs).
Original source is available under [MIT OR Apache-2.0](LICENSE.md).
See [third-party notices](THIRD_PARTY.md), [contributing](CONTRIBUTING.md)
and [security](SECURITY.md).
