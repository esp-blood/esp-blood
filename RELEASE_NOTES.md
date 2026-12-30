# esp-blood v0.1.0-alpha

**Source only · ESP32-S3**

This first release lets you boot a bare-metal Blood program on ESP32-S3
CPU0 or call Blood functions from an ESP-IDF component. Start with the
[QEMU console example](https://github.com/esp-blood/esp-blood/blob/v0.1.0-alpha/README.md#run-your-first-program).
It needs only the SDK and command-line tools, with no physical board.

## Components

| Release notes | What's included |
| --- | --- |
| [esp-hal](https://github.com/esp-blood/esp-hal/blob/v0.1.0-alpha/RELEASE_NOTES.md) | ROM startup, 76 peripheral functions, UART formatting, an arena allocator, cooperative tasks and offline backtraces |
| [esp-tools](https://github.com/esp-blood/esp-tools/blob/v0.1.0-alpha/RELEASE_NOTES.md) | The `esp` command for builds, image packaging, verification and QEMU |
| [esp-pacs](https://github.com/esp-blood/esp-pacs/blob/v0.1.0-alpha/RELEASE_NOTES.md) | A generator for 435 selected register constants across 18 blocks |
| [esp-idf](https://github.com/esp-blood/esp-idf/blob/v0.1.0-alpha/RELEASE_NOTES.md) | Optional CMake integration for ESP-IDF 6.0.2 |
| [esp-bsp](https://github.com/esp-blood/esp-bsp/blob/v0.1.0-alpha/RELEASE_NOTES.md) | Drivers and image settings for the standard SenseCAP Watcher |
| [demos](https://github.com/esp-blood/demos/blob/v0.1.0-alpha/RELEASE_NOTES.md) | A Watcher application, RAM diagnostics and optional ESP-IDF comparison builds |

## Reproduce this release

Use the `v0.1.0-alpha` tags together. [versions.lock](https://github.com/esp-blood/esp-blood/blob/v0.1.0-alpha/versions.lock)
records the exact commits. The [offline workspace check](https://github.com/esp-blood/esp-blood/blob/v0.1.0-alpha/README.md#reproduce-a-compatible-set)
compares the dependency pins and register snapshot digest with those commits.

For an existing workspace, point `ESP_BLOOD_ROOT` at `esp-hal` and use
the `esp-tools` revision in `esp-hal/tools.rev`. The SDK includes its register
snapshot. Place other repositories beside the SDK, or set
`ESP_BLOOD_BSP_ROOT` for the board package and `ESP_BLOOD_IDF_ROOT` for
the CMake adapter. Rebuild and retest after changing revisions.

## Requirements and limits

- The standalone installer runs on macOS with Apple silicon. Blood 0.0.27
  runs the host tools. A pinned Blood 0.0.25 fork compiles Xtensa code.
- The runtime uses a cooperative scheduler on CPU0. Interrupt dispatch,
  multicore execution, Wi-Fi and Bluetooth are outside this release.
  APIs and image formats may change.
- Keep the QEMU image off devices. It starts at virtual flash offset zero.
  Emulation cannot establish physical timing or reliability. The
  [Watcher observations](https://github.com/esp-blood/demos/blob/v0.1.0-alpha/docs/watcher-validation.md)
  cover one standard unit of unknown PCB revision.
- This release includes no firmware binaries, vendor panel table,
  toolchain archives or recovery image.

## License

Original source is available under [MIT OR Apache-2.0](https://github.com/esp-blood/esp-blood/blob/v0.1.0-alpha/LICENSE.md).
See [third-party notices](https://github.com/esp-blood/esp-blood/blob/v0.1.0-alpha/THIRD_PARTY.md) for separate terms.
