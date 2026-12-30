<h1 align="center">esp-blood</h1>
<p align="center"><strong>Write ESP32 firmware in Blood.</strong></p>
<p align="center">
  <a href="https://github.com/esp-blood/esp-hal#boot-a-console-program-in-qemu">Quick start</a> ·
  <a href="versions.lock">Compatible revisions</a> ·
  <a href="RELEASE_NOTES.md">Release notes</a> ·
  <a href="README.zh_CN.md">简体中文</a>
</p>

Build a standalone program for the ESP32-S3 in [Blood](https://github.com/anomalyco/blood),
or call Blood functions from an existing ESP-IDF project. This index connects
the six repositories that implement and test those paths.

> **v0.1.0-alpha · Private source preview**
>
> First target **ESP32-S3 · Xtensa CPU0**. The native toolchain runs on
> Apple Silicon macOS. APIs and image formats may change.

## Run your first program

Start with Git, Bash and the Blood 0.0.27 host compiler. Clone the SDK
and select the revision of [esp-tools](https://github.com/esp-blood/esp-tools)
recorded in `esp-hal/tools.rev`. Add its `bin` directory to `PATH` and
run the SDK checks from the SDK root.

```bash
git clone https://github.com/esp-blood/esp-hal.git
git clone https://github.com/esp-blood/esp-tools.git
git -C esp-tools checkout --detach "$(cat esp-hal/tools.rev)"
export PATH="$PWD/esp-tools/bin:$PATH"
cd esp-hal
esp run tools/ci/check
```

This checks the register snapshot and foreign function declarations.
Then follow the [QEMU guide](https://github.com/esp-blood/esp-hal#boot-a-console-program-in-qemu)
to boot the [console example](https://github.com/esp-blood/esp-hal/tree/main/tests/rt/hello).
Look for `ESP-BLOOD S3 OK` on UART0. You can do this without ESP-IDF
or a physical device.

## Choose a repository

| I want to… | Repository | What lives there |
| --- | --- | --- |
| Build, verify or run a firmware image | [esp-tools](https://github.com/esp-blood/esp-tools) | Blood command-line tools, image packaging and QEMU checks |
| Boot from ROM or drive a peripheral | [esp-hal](https://github.com/esp-blood/esp-hal) | HAL, startup, allocation, scheduling, console and backtraces |
| Check register addresses and masks | [esp-pacs](https://github.com/esp-blood/esp-pacs) | Register maps, generator and upstream comparisons |
| Add Blood to an ESP-IDF project | [esp-idf](https://github.com/esp-blood/esp-idf) | Optional CMake adapter for a static archive and its header |
| Reuse drivers for a specific device | [esp-bsp](https://github.com/esp-blood/esp-bsp) | Hardware configuration, drivers and image profiles |
| Build a complete application | [demos](https://github.com/esp-blood/demos) | Examples, integration tests and hardware observations |

## Reproduce a compatible set

Clone the six repositories alongside this index. The [lock file](versions.lock)
records full Git commits. From the index root, use the pinned `esp-tools`
to check the guides and lock format, then verify the dependencies offline.

```bash
esp run .github/check
esp run .github/check --workspace ..
```

The first command checks both guides and the lock format. It requires
no sibling checkouts once `esp` is installed. The second reads committed
Git objects, leaving working trees untouched. It checks every revision,
the consumer pins (including `esp-hal/tools.rev`) and the SHA-256 digest
of the register snapshot. Review the
[architecture](https://github.com/esp-blood/esp-hal/blob/main/docs/architecture.md),
[coverage](https://github.com/esp-blood/esp-hal/blob/main/docs/parity.md)
and [roadmap](https://github.com/esp-blood/esp-hal/blob/main/docs/roadmap.md)
before choosing a target.

## Project

Independent of Espressif and [esp-rs](https://github.com/esp-rs).
The proposed source license is `MIT OR Apache-2.0`. The [private terms](LICENSE.md)
remain in force. See [credits](THIRD_PARTY.md), [contributing](CONTRIBUTING.md)
and [security](SECURITY.md).
