# Agent guide

This private checkout owns the SDK. Keep board-specific applications in
[esp-blood/demos](https://github.com/esp-blood/demos). Begin with `git status --short --branch` and preserve unrelated edits.
Read [architecture](docs/architecture.md), [roadmap](docs/roadmap.md), and the
[coverage map](docs/parity.md) before changing a layer.

## Work in small verified steps

Follow the [pstack feature playbook](https://github.com/cursor/plugins/blob/af458a9b16b38f5777f6961c27cd628910380dfa/pstack/skills/poteto-mode/playbooks/feature.md)
within the owner's authorization.

1. Write the acceptance check first. Identify prerequisites, independent tasks,
   shared writes, and the smallest change each reviewer can verify.
2. Separate compiler, SDK, board, application, and test changes. Assign a
   single owner to shared build configuration and dependency locks.
3. Run the smallest relevant checks. Review the actual product of each stage.
   Record design decisions and their evidence in `docs/decisions.tsv`.
4. Review staged changes. Use the [commit rules](CONTRIBUTING.md). Use English
   for all commit messages, source, and engineering documents. Keep the two
   README files in sync. Only commit authorized work.
5. Stop at local review while private. Never push, post an issue, open a public
   PR, change visibility, or publish without explicit authorization.

## Layer boundaries

- Keep product behavior in Blood. Keep C adapters narrow. Use generated headers,
  fixed-width values, explicit lifetimes, and tested error paths across the ABI.
- Source every hardware claim next to its use. Pin the vendor reference, board
  revision, or measured evidence. Preserve unknowns and investigate conflicts.
- Keep toolchains, SDK caches, generated libraries, images, private logs, and
  secrets outside version control. Review dependency locks before updating them.
- Run `./tests/check-sdk.sh host` for package changes. For target code, use
  the [activated IDF environment](docs/build.md) to run
  `./tests/check-sdk.sh esp32s3`. Check the actual archive and callback symbols.
  Test consumer changes against an explicit commit in the demos repository.
  Keep applications, board firmware builds, and physical observations there.
  Shared board drivers belong under `boards/` with their SDK contract tests
  in `tests/boards/`. Do not import a demo or a component tree into the SDK.
- For native peripheral changes, follow the [HAL guide](docs/hal.md). Run
  `./tests/check-hal.sh host`, `./tests/check-hal.sh esp32s3` and
  `./tests/check-hal.sh native`. For native runtime or compiler changes,
  also run `./tests/check-native-hal.sh`. Check the packaged library and
  the final link without IDF activation. Never infer board pin availability
  from a chip mask.
- For [PAC](docs/pac.md) edits, regenerate the Blood constants, run
  `python3 tests/check-pac.py` and compare with the pinned upstream inputs.
  Keep independent register expectations in the host tests.
- For [standalone startup](docs/standalone.md), use the standalone toolchain
  and run `python3 tests/check-rt.py`. Check the actual application image,
  negative cases, emulated UART and CPU0 PC. Report QEMU separately from
  physical tests. Keep the offset-zero fixture off devices.
- For native packages and board drivers run `python3 tests/check-packages.py host`
  and `python3 tests/check-packages.py esp32s3`. Follow the [standalone guide](docs/standalone.md#native-packages)
  to check the optional panel profile. Run `python3 tests/esp-backtrace/check.py`
  for startup, capture or decoder changes.
- A device write requires current authorization, board identity, revision, and
  confirmed port. Never infer identity from a serial path. Never erase by default.
  Record only sanitized observations with image and source identity.
- Notify the owner when the [release criteria](docs/roadmap.md) are met.
  Hardware evidence alone grants no publication rights. See [private terms](LICENSE.md).
