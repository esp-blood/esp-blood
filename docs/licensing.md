# Release license review

[Current terms](../LICENSE.md) apply during development. This list records upstream
inputs and work required for a public release. A tool's license alone cannot
establish which runtime code or data appears in firmware.

| Input | Use and review |
| --- | --- |
| [esp-rs](parity.md) | Design and capability reference. Track files and authors individually if a later change imports code. |
| [Blood host](https://github.com/anomalyco/blood/releases/tag/v0.0.27) and [experimental compiler](https://github.com/mutatrum/blood/tree/8521d2dbd97fa33a1e9e7880b8ab32edcc11819b) | Inspect MIT terms, embedded runtime, standard library, THIRD-PARTY-NOTICES and Unicode data for the exact build. Retain applicable notices. |
| [ESP-IDF](https://github.com/espressif/esp-idf/tree/v6.0.2) | Review each linked SDK component, submodule, managed component and any vendor binary separately. Use the dependency lock and linker map. |
| [Espressif LLVM](https://github.com/espressif/llvm-project/releases/tag/esp-20.1.1_20250829) and GNU tools | External build tools. Identify linked runtime objects, exceptions, C library terms, and any obligations before distributing binaries. |
| [PAC](pac.md) and [startup](rt.md) | Check the numeric register map against its header lock. Review the original assembly against the listed Xtensa ABI references and retain applicable notices. |
| [QEMU](https://github.com/espressif/qemu/releases/tag/esp-develop-9.2.2-20250817) and [esptool](https://github.com/espressif/esptool) | Host tools only. Keep emulator binaries and Espressif ROM files outside the repository and application image. Review any redistribution separately. |
| [Watcher panel](watcher-panel.md) | Only the opt-in image can include repacked Espressif SPD2010 1.0.2 records. Retain attribution, modification notice, applicable notices and Apache-2.0 terms before distribution. No source table is bundled. |
| [pstack](https://github.com/cursor/plugins/tree/af458a9b16b38f5777f6961c27cd628910380dfa/pstack) | Process reference. No plugin files bundled. |

Application and board dependencies have their own
[demo license review](https://github.com/esp-blood/demos/blob/main/docs/licensing.md).

## Before a public license change

1. Map each distributed file to its origin, version, hash, copyright holders,
   license, notices, and changes. Include generated inputs, assets, and binaries.
2. Review source and firmware separately. Exclude unresolved inputs. Ensure a
   fresh checkout can obtain permitted external dependencies independently.
3. Check contributor rights and record written approval from the project owner.
4. Only after approval, replace the private notice with a dual-license statement,
   add complete [MIT](https://spdx.org/licenses/MIT.html) and
   [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0.txt) texts, set the
   correct copyright holder, and identify original files with SPDX expressions.
   Keep third-party identifiers and notices intact.
5. Rebuild, audit history and archives for private material, then ask the owner
   for an explicit publication action. A successful audit leaves visibility unchanged.
