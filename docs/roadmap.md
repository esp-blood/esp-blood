# Roadmap

The first native candidate targets ESP32-S3 with direct ROM boot. The Watcher demo
provides the initial board-specific integration test. Keep the ESP-IDF variant
as a separate comparison. Track the [qualification checklist](qualification.md).
The [coverage map](parity.md) defines the wider goal. The
[demo verification record](https://github.com/esp-blood/demos/blob/main/docs/verification.md) describes observed results.
These are planning estimates for one engineer with hardware available.
Compiler or BSP defects can extend them. No release date is committed.

## Current progress

The [native Watcher demo](https://github.com/esp-blood/demos/blob/main/docs/native.md)
boots from a [dedicated flash image](watcher-flash.md). The chip ROM loads
CPU0 startup and the Blood application into SRAM. The IDF control remains
available for comparison. The [native HAL](hal.md)
now includes SPI DMA, SPI3 QSPI, I2C0, multichannel LEDC, I²S transmit,
ADC1 and RMT transmit on top of the [S3 PAC](pac.md). It also supports
[octal PSRAM](psram-map.md), [solid fills](watcher-panel.md#solid-rectangles)
and [audio level measurement](watcher-mic.md). The [CPU0 startup](rt.md)
runs the allocator, scheduler and console in [QEMU](standalone.md).
A separate [Watcher probe](watcher.md) exercises the wheel decoder there.
The [fault decoder](esp-backtrace.md) checks live windows and spilled frames.

The [physical record](https://github.com/esp-blood/demos/blob/3d6bbf34eb03aa5d06311b11f387ee7437bec96d/docs/watcher-validation.md) covers one Watcher.
The unit ran from battery and restarted from Flash. Independent RAM tests
exercised PSRAM, audio input and the scheduler. PCB identity, repeatability,
clock margins, watchdog behavior and recovery under sustained peripheral
load still require [qualification](qualification.md). Keep the Watcher
baseline intact.

## Native Watcher bring-up

1. Match PCB, flash, PSRAM, power-hold circuit and reset behavior to one
   device. Define a recoverable board boot layout. Keep the offset-zero
   QEMU fixture off hardware.
2. Verify the console, watchdog handoff and a stable clock. Observe the
   I2C0 pull-ups, expander inputs, encoder signals and post-boot pad ownership.
3. Verify the LCD rail delay and [panel setup](watcher-panel.md), including
   color byte order. Check backlight timing and current limits. Characterize
   touch latency and shared-bus fault recovery under sustained input.
4. Reuse the demo's Blood rendering and input behavior through native services.
   Compare recovery, memory and latency with the pinned IDF control. Qualify
   any audio, storage and radio paths separately.

## SDK milestones and integration checks

| Unit | Effort | Deliverable and evidence required to close |
| --- | ---: | --- |
| M0 · Build and call Blood | 3–5 days | Pin the compiler and IDF, test signed inputs and callback failures on the host, build both images, inspect the ELF, then observe the C → Blood → C path on the board. |
| M1 · Runtime | 5–10 days | Test the actual C ABI and alignment, heap exhaustion, trap behavior, task entry and exit, isolation across two tasks, and at least 10,000 on-device calls. Measure RAM and stack margins. |
| M2 · SDK | 5–8 days | Generate a small `sys` surface, add Blood GPIO, timer, I²C, and SPI adapters, test failure cleanup, and exercise one event service with host fakes and real peripherals. |
| M3 · Board | 5–8 days | Establish a revision-specific board package. Serialize expander access, test display, wheel, button, and touch together, and check reset and recovery. Qualify audio, storage, power reporting, and camera separately. |
| M4 · Offline application | 3–5 days | Render an interactive face or status screen, change state with wheel and touch, recover from input faults, and compare input latency with the C control. |
| M5 · Distribution rehearsal | 4–7 days | Rebuild on a clean machine, review source access, licenses, and notices, run a private hardware qualification, and prepare installation instructions and a support table. |

The estimate totals 25–43 engineering days. M0 enables runtime experiments.
Host interface work can proceed while hardware is unavailable. M3 depends
on the M1 ownership model and the M2 interfaces. Keep the C comparison
available through M5. Close each unit with the smallest repeatable test.

## Planned expansion

| Version | Next capability | Exit check |
| --- | --- | --- |
| 0.1 | Native Watcher, with an ESP-IDF control | Meet the release criteria below on one named revision. |
| 0.2 | A second S3 board, then Wi-Fi and audio | Run a shared example unchanged on the supported boards. Verify each service on eligible hardware. Candidates include XIAO ESP32-S3 and reTerminal Sticky. |
| 0.3 | RISC-V on IDF, starting with C3 and C6, then P4 | Add separate target and board records. Repeat host, ABI, image, and device checks. |
| 0.4 | Extend bare-metal support from ESP32-S3 to C6 | Confirm physical boot without IDF drivers. Exercise interrupts, timer, GPIO and one bus with portable contracts. |
| 0.5 | Scheduling and radio | Check concurrency, coexistence, recovery, and protocol-specific licensing on each eligible chip. |
| 1.0 | Documented family coverage | Resolve all 13 primary and 3 coprocessor entries in the pinned map. Publish a per-feature support matrix only after approval. Keep gaps explicit. |

## Private release criteria

These are proposed acceptance thresholds. Count only observations tied to
a source revision, toolchain, configuration, image digest, board revision,
and test procedure.

- [ ] Reproduce both variants from a clean checkout with the reviewed locks.
      Verify bootloader, partition table, image identity, and recovery procedure.
- [ ] Confirm 100 cold boots without an unexpected reset and a 24-hour soak
      without a crash, watchdog reset, or progressive memory loss.
- [ ] Complete the two-task and 10,000-call checks. Verify physical input,
      display, recovery, and concurrent peripheral use. Repeat after ABI changes.
- [ ] Compare flash, RAM, task margins, and latency to the matched C baseline.
      Explain any regression and document limits on the supported feature set.
- [ ] Review [licensing](licensing.md), outside dependencies, private data,
      history, and contributor rights. Prepare release notes with known gaps.
- [ ] Notify the owner with the evidence and unresolved risks. Wait for an
      explicit public release decision. Keep the source and artifacts private
      even when all technical checks pass.
