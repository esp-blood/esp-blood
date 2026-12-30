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
the five repositories that implement and test those paths.

> **v0.1.0-alpha · Private source preview**
>
> First target **ESP32-S3 · Xtensa CPU0**. The native toolchain runs on
> Apple Silicon macOS. APIs and image formats may change.

## Run your first program

Start with just the native SDK. Follow its
[toolchain setup](https://github.com/esp-blood/esp-hal#boot-a-console-program-in-qemu)
to boot a small program in QEMU. Look for `ESP-BLOOD S3 OK` on UART0.
You can do this without ESP-IDF or a physical device.

```bash
git clone https://github.com/esp-blood/esp-hal.git
cd esp-hal
python3 tools/ci/check.py
```

This first check needs Python 3.12 and Bash. It checks the register
snapshot and foreign function declarations. The
[console example](https://github.com/esp-blood/esp-hal/tree/main/tests/rt/hello)
shows how to bind an output service and write bytes in Blood.

## Choose a repository

| I want to… | Repository | What lives there |
| --- | --- | --- |
| Boot from ROM or drive a peripheral | [esp-hal](https://github.com/esp-blood/esp-hal) | HAL, startup, allocation, scheduling, console and backtraces |
| Check register addresses and masks | [esp-pacs](https://github.com/esp-blood/esp-pacs) | Register maps, generator and upstream comparisons |
| Add Blood to an ESP-IDF project | [esp-idf](https://github.com/esp-blood/esp-idf) | Optional CMake adapter for a static archive and its header |
| Reuse drivers for a specific device | [esp-bsp](https://github.com/esp-blood/esp-bsp) | Hardware configuration, drivers and image profiles |
| Build a complete application | [demos](https://github.com/esp-blood/demos) | Examples, integration tests and hardware observations |

## Reproduce a compatible set

Start in this index checkout with the other five repositories cloned
beside it. The [lock file](versions.lock) records full Git commits.
Run the following command to compare their dependencies offline.

```bash
python3 .github/check.py --workspace ..
```

The check reads committed Git objects, leaves working trees untouched
and reports missing revisions. CI checks both guides and the lock format
without access to sibling repositories. Review the
[architecture](https://github.com/esp-blood/esp-hal/blob/main/docs/architecture.md),
[coverage](https://github.com/esp-blood/esp-hal/blob/main/docs/parity.md)
and [roadmap](https://github.com/esp-blood/esp-hal/blob/main/docs/roadmap.md)
before choosing a target.

## Project

Independent of Espressif and [esp-rs](https://github.com/esp-rs).
The proposed source license is `MIT OR Apache-2.0`. The [private terms](LICENSE.md)
remain in force. See [credits](THIRD_PARTY.md), [contributing](CONTRIBUTING.md)
and [security](SECURITY.md).
