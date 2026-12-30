# ESP32-S3 peripheral access map

[esp-pac](../esp-pac/generate.py) generates [Blood constants](../esp-hal/esp32s3/pac.blood)
inside the `esp32s3_hal` namespace. Each `PAC_<block>_BASE` is a byte address.
A register such as `PAC_UART0_STATUS` has an absolute address. A field such
as `PAC_UART0_TXFIFO_CNT_MASK` already includes its shift. The HAL owns
MMIO, access ordering, and side effects. The map makes no claim about pad
availability, resource ownership, or safe write sequences.

The [reviewed input](../esp-pac/esp32s3.regs) covers selected registers in
GPIO, IO_MUX, SYSTEM, TIMG1, SPI2, SPI3, I2C0, I2C1, UART0, UART1, LEDC,
GDMA, I2S0, RMT, APB_SARADC, RTC_CNTL, RTC_IO, and SENS. Indexed registers
include representative entries such as GPIO pin 0 and LEDC channel 0.
The driver must validate indices and apply the documented stride. A shared
register layout does not establish identical controller capabilities.

## Regenerate offline

Use Python 3.9 or newer at the SDK root. The first command writes the file.
The second checks it byte for byte and rejects invalid sample maps.
Both work without an ESP-IDF installation.

```bash
python3 esp-pac/generate.py
python3 tests/check-pac.py
```

For a read-only drift check, run `python3 esp-pac/generate.py --check`.
The output records SHA-256 hashes of the generator, register map, and
[header lock](../esp-pac/headers.sha256). Edit only the inputs. A block
starts with `@NAME` and a hexadecimal base. Each of the pairs I2C0/I2C1
and SPI2/SPI3 shares a single list of registers and fields. Write both
name/base pairs on the same line. The generator emits absolute addresses
and masks under each instance's own prefix.

Register rows use hexadecimal byte offsets in ascending order. Fields use
inclusive decimal `high:low` bit positions. The generator checks alignment
and overlap using 1 KiB windows for RTC_CNTL, RTC_IO, and SENS and 4 KiB
windows elsewhere. It rejects out-of-window offsets, duplicate names and
overlapping fields.

## Check against the sources

Use a local [ESP-IDF 6.0.2 source tree](https://github.com/espressif/esp-idf/tree/7101770dc6db2667b3c477cc31365dd1acd6db4e/components/soc/esp32s3/register/soc)
and the pinned [esp-pacs S3 module](https://github.com/esp-rs/esp-pacs/blob/a3fedc7cd9050873a2a09970f7daca1abaf3a3ff/esp32s3/src/lib.rs).
Set `IDF_SOURCE` and `ESP_PACS_SOURCE` to the respective checkout roots.
Each flag can run separately.

```bash
python3 tests/check-pac.py --headers "$IDF_SOURCE" \
    --esp-pacs "$ESP_PACS_SOURCE/esp32s3/src/lib.rs" --blood
```

- `--headers` verifies the selected header hashes relative to `components/`.
  Host `cc` checks every address and mask with C17 static assertions.
  For each I2C instance, the check binds `DR_REG_I2C_BASE` to
  `REG_I2C_BASE(0)` or `REG_I2C_BASE(1)` before checking its registers.
- `--esp-pacs` checks the Rust source hash and compares all 18 bases.
  The Rust name for GDMA is `DMA`.
- `--blood` uses the [host compiler](build.md) to read every constant in a
  temporary HAL test. Run the [HAL checks](hal.md) separately for Xtensa.

The map records selected numeric facts from Espressif Systems (Shanghai)
CO LTD headers under Apache-2.0. The Rust module serves as an independent
reference. No vendor implementations are included. Keep both pins and
the [license review](licensing.md) current when changing the source data.
