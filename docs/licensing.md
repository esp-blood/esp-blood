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

See the [private Watcher review](qualification.md) for the hardware evidence.

## Native Watcher inputs

The [esp-hal manifest](https://github.com/esp-rs/esp-hal/blob/2332dba50b78db7cb5c64eeecbde4b3560f188e5/esp-hal/Cargo.toml)
uses `MIT OR Apache-2.0`. This is the proposed model for original work.
Review imported files and derived data under their own terms.

- The [Seeed BSP](https://github.com/Seeed-Studio/SenseCAP-Watcher-Firmware/tree/8e37f7ccd3d836bb99f483e0f6e74e8252406644/components/sensecap-watcher)
  and [schematic](https://github.com/Seeed-Studio/OSHW-SenseCAP-Watcher/blob/3ca69aefa8441f57d38993a39df714048633d032/Hardware/SenseCAP_Watcher_v1.0_SCH.pdf)
  provide hardware references. Keep any adapted tables separate from
  pin and register references in the inventory.
- The [Blood touch driver](../boards/sensecap-watcher/touch.blood) cites
  Espressif's SPD2010 touch protocol and CodeCraft's modified 0.0.1 driver
  at `e9305c779f520c05e86f51ff16dcbaf0073dd83d`. That C file carries
  Espressif's 2023 Apache-2.0 notice and a CodeCraft modification note.
  Review any translated material separately from the LCD data below.
- The host and target compiler packages contain distinct
  `THIRD-PARTY-NOTICES.md` files. Check the target fork's
  [notices](https://github.com/mutatrum/blood/blob/8521d2dbd97fa33a1e9e7880b8ab32edcc11819b/THIRD-PARTY-NOTICES.md)
  against the linked objects. A static link can still include library code.
- The SDK and demo share the [README artwork](assets/esp-blood.png).
  Confirm rights to the asset and review its embedded provenance metadata.

## Inspect the panel data in a native image

The [panel generator](../tools/watcher_panel.py) repacks the commands from
`esp_lcd_spd2010.c` 1.0.2 into 408 indexed records for Watcher RGB565.
The two [historical image pairs](https://github.com/esp-blood/demos/blob/21a74e2c387b9dd0803c703dd3aa6841a478af39/docs/native.md#bench-record)
each contain one copy of the 2,856-byte stream in both ELF and BIN.

Set `PANEL_SOURCE` to the [pinned source](watcher-panel.md#optional-startup-input-and-host-replay).
Set `out` to the directory containing the new native image pair.
Run from the SDK revision used by the demo.

```bash
python3 -B - "$PANEL_SOURCE" "$out" <<'PY'
import hashlib
import sys
from pathlib import Path
from tools import verify_rt, watcher_panel

stream = watcher_panel.startup(sys.argv[1])
out = Path(sys.argv[2])
elf = (out / "watcher.elf").read_bytes()
image = (out / "watcher.bin").read_bytes()
verify_rt.verify(elf, image, watcher=True)
for label, data in (("ELF", elf), ("BIN", image)):
    if data.count(stream) != 1:
        sys.exit(f"{label} expected one copy of the panel data")
    print(label, hashlib.sha256(data).hexdigest())
print("SPD2010", len(stream), hashlib.sha256(stream).hexdigest())
PY
```

The command checks the input hash, the packed records and the image pair.
It cannot determine which other third-party code or data the image contains.

For a distribution that includes the stream, retain the attribution
`2023 Espressif Systems (Shanghai) CO LTD` and the generator's change note.
Include the [component license](https://github.com/espressif/esp-iot-solution/blob/1f855ac00e3fdb33773c8ba5893d4f98f1d9b576/components/display/lcd/esp_lcd_spd2010/license.txt).
The 1.0.2 component package has no separate `NOTICE` file. Its `license.txt`
has SHA-256 `cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30`.
Check applicable upstream notices under
[Apache-2.0 section 4](https://www.apache.org/licenses/LICENSE-2.0)
for every distribution.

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
