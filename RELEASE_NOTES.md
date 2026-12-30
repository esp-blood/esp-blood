# esp-blood v0.1.0-alpha

**Private release draft · Source only · ESP32-S3**

This first preview targets developers who want to run Blood on one
Xtensa CPU, inspect peripheral access or add a Blood library to ESP-IDF.
Start with the [QEMU console example](https://github.com/esp-blood/esp-hal#boot-a-console-program-in-qemu).
No hardware is needed for that path.

## What is included

| Component | Scope | Release notes |
| --- | --- | --- |
| esp-tools | Blood commands for builds, image packaging, verification and QEMU | [Host tools](https://github.com/esp-blood/esp-tools/blob/main/RELEASE_NOTES.md) |
| esp-hal | 76 native peripheral functions, ROM startup, UART formatting, arena allocator, cooperative tasks and offline fault decoding | [Native SDK](https://github.com/esp-blood/esp-hal/blob/main/RELEASE_NOTES.md) |
| esp-pacs | 435 selected register constants across 18 blocks, with reproducible generation | [Register data](https://github.com/esp-blood/esp-pacs/blob/main/RELEASE_NOTES.md) |
| esp-idf | Optional CMake integration for ESP-IDF 6.0.2 | [Component adapter](https://github.com/esp-blood/esp-idf/blob/main/RELEASE_NOTES.md) |
| esp-bsp | Device drivers and physical image profiles | [Hardware support](https://github.com/esp-blood/esp-bsp/blob/main/RELEASE_NOTES.md) |
| demos | Standalone application, RAM diagnostics and optional comparison builds | [Applications](https://github.com/esp-blood/demos/blob/main/RELEASE_NOTES.md) |

## Migrating a private checkout

The SDK moved to [esp-hal](https://github.com/esp-blood/esp-hal).
Point `ESP_BLOOD_ROOT` there. Place other checkouts beside it, or set
`ESP_BLOOD_BSP_ROOT` for the device package and `ESP_BLOOD_IDF_ROOT` for
the CMake adapter. The native SDK includes a locked register snapshot.
It needs neither a generator checkout nor an ESP-IDF installation.

Use [versions.lock](versions.lock) to select all six revisions, including
the new [esp-tools](https://github.com/esp-blood/esp-tools) checkout.
Install its `esp` command on `PATH`. The SDK records the matching tools
commit in `tools.rev`. From the index root, run `esp run .github/check`
for the guides and lock format. Add `--workspace ..` to check the
committed dependency pins and register snapshot [offline](README.md#reproduce-a-compatible-set).
When changing the combination, rerun consumer tests and rebuild from
source. Recheck hardware evidence against the actual image.

## Validation and limitations

- Native builds target Apple Silicon macOS with Blood 0.0.27
  for the host and the pinned experimental 0.0.25 toolchain for Xtensa.
- Register checks compare against pinned Espressif inputs and esp-rs
  base addresses. Host simulations and QEMU cannot establish physical
  timing or reliability. Read the application-specific evidence separately.
- The scheduler is cooperative on CPU0. Interrupt dispatch, multicore
  execution, Wi-Fi, Bluetooth and additional processors remain outside
  this preview. Expect API changes.
- The emulator fixture starts at virtual flash offset zero. Keep it off
  devices. No binary, vendor table, SDK toolchain or recovery image
  is distributed with these sources.

## Status and credits

The [current terms](LICENSE.md) apply. Original contributions are proposed
for `MIT OR Apache-2.0`, subject to owner and rights review. Keep the
[attribution file](THIRD_PARTY.md) and each component's notices with its
source. This draft does not authorize publication.
