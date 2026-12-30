# Blood on ESP microcontrollers

The SDK provides a build boundary between Blood packages and native applications.
Its [coverage map](parity.md) tracks the esp-rs ecosystem across the ESP family.
The first cross-compilation target is ESP32-S3.

## Today's SDK

```mermaid
flowchart LR
    A["Blood package"] --> B["build-library.sh"]
    B --> C["Static archive + C header"]
    C --> D["Host C harness"]
    C --> E["ESP-IDF component"]
    E --> F["Watcher firmware"]
    G["esp-pac register map"] --> H["esp-hal in Blood"]
    H --> I["Native link"]
    J["esp-rt startup and linker script"] --> I
    A --> I
    L["esp-alloc, esp-rtos, esp-println"] --> I
    M["Watcher BSP"] --> H
    I --> K["ROM image in QEMU"]
    K --> N["esp-backtrace on host"]
```

The [build driver](../tools/build-library.sh) isolates package sources,
compiler state, and outputs. It selects the upstream compiler for the host
or the [pinned fork](../tools/bootstrap-compiler.sh) for Xtensa.
The [CMake helper](../esp-idf/blood.cmake) imports the archive and exposes
the generated header. An application supplies its service callbacks.

The [ABI fixture](../tests/abi) is board independent. A host process exercises
the C → Blood → C call. Target inspection checks machine type and symbols.
Neither check can qualify a device. See the [build guide](build.md).

The [ESP32-S3 HAL](hal.md) is a second path. One Blood package owns GPIO,
TIMG1/T1, I2C0/1, SPI2/3, UART0, LEDC PWM, GDMA, I2S0 transmit and input level, octal PSRAM, ADC1,
RMT transmit, clock gates and signal routing. All drivers share
a single memory service implemented by two Xtensa assembly functions.
The standard profile uses the Blood runtime. The [native profile](native-hal.md)
retains only the checked scalar entry points and their live dependencies.
The [CPU0 runtime](rt.md) links the native HAL with a standalone Blood
entry. [QEMU](standalone.md) boots the actual ESP image via its emulated
ROM, checks the UART0 line and inspects the return PC. This covers console
transmission using the ROM configuration. All other peripheral behavior
still needs separate hardware evidence.

[Optional services](standalone.md#native-packages) use this same native
link. `esp-println` uses the HAL's UART0. `esp-alloc` and `esp-rtos` use
the two memory primitives for explicitly owned data. `esp-backtrace`
runs on the host with a stopped CPU capture and the exact ELF.
The [native Watcher package](watcher.md) imports HAL functions and
contains no product application, FreeRTOS task or IDF component.

## Repository boundary

[esp-blood/demos](https://github.com/esp-blood/demos) owns each application's
policy, board references, Kconfig, component lock, image verification, and
hardware test plan. The demo records an exact SDK commit in `sdk.rev`.
The native build exports that SDK commit into temporary storage. The IDF
control stages three files. Neither build consumes SDK working tree edits. The SDK has no build-time dependency on a demo.
The [Watcher example](https://github.com/esp-blood/demos/tree/main/examples/watcher)
is the first integration consumer. Application-specific checks belong there.

## Intended package boundaries

The table defines responsibilities as the SDK grows. Introduce a package
when a testable consumer exists. Current implementation is limited to the paths above.

| Layer | Proposed packages or location | Responsibility |
| --- | --- | --- |
| Applications | `esp-blood/demos` | User interaction, state, rendering, and task policy. |
| Boards | `boards/` | Pin and power data by revision, safe initialization, bus ownership, and teardown. Watcher currently covers the expander, wheel, backlight and SPI3 panel path. I2C1 polls the SPD2010 for a touch point. I2C0 also controls the power latch and audio codecs. Applications reserve DMA and mapped PSRAM explicitly. |
| Portable contracts | `embedded/` | Blood services for GPIO, time, I/O, storage, graphics, and events. A caller supplies providers. Tests use deterministic substitutes. |
| SDK path | `esp-idf/` | Generate allowlisted declarations for `sys`, implement typed drivers in `hal`, compose network, storage, and event services in `svc`. IDF owns startup and FreeRTOS. |
| Bare-metal path | `esp-pac/`, `esp-hal/`, `esp-rt/`, `esp-rtos/`, `esp-radio/` | Generate register access, implement startup, ROM calls, drivers, synchronization, optional scheduling, and eligible radio adapters. |
| Execution | `esp-alloc/`, `esp-println/`, `esp-backtrace/`, `esp-rtos/` | Define allocation, alignment, traps, thread-local state, task entry and exit, and logging per backend. |
| Targets and tools | `metadata/`, `tools/`, external compiler | Resolve chip, ISA, SDK, compiler, linker, image format, and host tools from pinned inputs. Reject unsupported combinations. |

Keep compiler pins and SDK tests with the interfaces they protect.
New packages need an independent consumer and a repeatable check before
they warrant a separate repository.

## Backend choice

Use one owner per peripheral. The native Watcher demo uses the [dedicated ROM image](watcher-flash.md).
The comparison build keeps ESP-IDF startup and BSP drivers. The SDK tests its independent Watcher implementation
using host peripherals and a QEMU probe that never drives board pins.
The standalone runtime provides CPU0 startup and exception vectors.
Physical boot also needs a verified flash configuration, clocks and board map.
A target record must identify chip revision constraints, core type, supported
backend, memory layout, and board variant. Keep coprocessor images separate.

The [PAC generator](pac.md) consumes a reviewed ESP32-S3 register map
and records source digests. The checked-in Blood constants let the build
run offline. Validate the map against vendor headers and compare the base
addresses with esp-pacs when updating it. Verify side effects separately.

## ABI and concurrency rules

- Cross the boundary with fixed-width scalars first. Generate declarations.
  Wrap C macros, bitfields, unions, and opaque callbacks in small C functions.
  Add buffer APIs only with explicit length, alignment, lifetime, and aliasing tests.
- Give each resource one owner. Borrow panel handles for the BSP lifetime.
  Keep queued DMA buffers live through completion. Serialize shared expander,
  display, and input operations. Interrupt handlers may enqueue events only.
- Return expected driver failures as data. Define a separate policy for traps.
  Test allocation failures, task teardown, and stack margins before allowing
  a second Blood caller. Keep SDK errors available for diagnosis.
- Use the same pure tests on both backends as they appear. Measure image size,
  internal RAM, heap low-water mark, task stack margin, and input latency under
  matched configurations. Avoid inferring runtime cost from file size alone.

## Compiler risk

The [upstream target discussion](https://github.com/anomalyco/blood/issues/3561)
describes experimental Xtensa builds. The [community report](https://github.com/anomalyco/blood/issues/3561#issuecomment-8194570377)
raises task-local storage and alignment issues. A [follow-up](https://github.com/anomalyco/blood/issues/3561#issuecomment-8204804443)
raises literal reach for larger programs. Check the exact compiler, C library,
assembly, linked sections, and task behavior on Watcher. Another board's results
cannot qualify this combination. If a toolchain change breaks the target,
keep the C baseline and last verified toolchain available for comparison.
