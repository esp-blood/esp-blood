#!/usr/bin/env python3
"""Offline ESP32-S3 map checks and optional source and compiler checks."""
import argparse
import re
import shutil
import subprocess
import sys
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "esp-pac"))
import generate as pac


def check(condition, message):
    if not condition:
        sys.exit(f"PAC: {message}")


def offline():
    subprocess.run([sys.executable, str(pac.HERE / "generate.py"), "--check"], check=True)
    source = pac.MAP.read_text()
    symbols = pac.symbols(source)
    literals = re.findall(r"^priv const (PAC_\w+): u32 = 0x([0-9a-f]{8})u32$",
                          pac.OUTPUT.read_text(), re.MULTILINE)
    check([(name, int(word, 16)) for name, word in literals] == list(symbols.items()),
          "missing or wrong Blood declaration")
    invalid = [
        ("@GPIO", "@UNKNOWN"),
        ("@SYSTEM", "@GPIO"),
        ("60004000", "60009000"),
        ("OUT_W1TC 00c", "OUT_W1TS 00c"),
        ("OUT_W1TC 00c", "OUT_W1TC 008"),
        ("OUT_W1TC 00c", "OUT_W1TC 00d"),
        ("T1_EN=31:31", "T1_EN=32:31"),
        ("T1_EN=31:31", "T1_EN=30:31"),
        ("T1_EN=31:31", "T1_EN=31:30"),
    ]
    for old, new in invalid:
        try:
            pac.symbols(source.replace(old, new, 1))
        except ValueError:
            continue
        sys.exit(f"PAC accepted {new}")
    print(f"ESP32-S3 PAC passed {len(symbols)} declarations and {len(invalid)} invalid maps")
    return symbols


def macro(key):
    # Account for the instance naming in Espressif's S3 headers.
    block, name = next((b, key[len(b)+5:]) for b in pac.BLOCKS if key.startswith(f"PAC_{b}_"))
    if name == "BASE":
        special = {"TIMG1": "TIMERGROUP1", "UART0": "UART", "I2C1": "I2C1_EXT"}
        return f"DR_REG_{special.get(block, block)}_BASE"
    prefix = block.rstrip("012") + "_"
    if name.endswith("_MASK"):
        return ("" if block == "IO_MUX" else prefix) + name[:-5] + "_M"
    index = {"TIMG1": "(1)", "SPI2": "(2)", "UART0": "(0)", "UART1": "(1)"}
    return prefix + name + "_REG" + index.get(block, "")


def headers(idf, symbols):
    components = idf / "components"
    soc = components / "soc/esp32s3"
    # i2c_reg.h expects its caller to select the instance for DR_REG_I2C_BASE.
    code = ["#define DR_REG_I2C_BASE REG_I2C_BASE(1)"]
    for row in pac.HEADERS.read_text().splitlines():
        digest, path = row.split()
        header = components / path
        check(sha256(header.read_bytes()).hexdigest() == digest, f"unverified header {path}")
        if path.endswith("_reg.h"):
            code.append(f'#include "soc/{header.name}"')
    for key, value in symbols.items():
        code.append(f'_Static_assert((uint32_t)({macro(key)}) == {value}u, "{key}");')
    subprocess.run(["cc", "-std=c17", "-fsyntax-only", "-I", soc / "include",
                    "-I", soc / "register", "-I", components / "esp_common/include",
                    "-x", "c", "-"], input="\n".join(code) + "\n", text=True, check=True)
    print(f"Matched {len(symbols)} values against pinned ESP32-S3 C headers")


def rust(path, symbols):
    # esp-rs/esp-pacs a3fedc7cd9050873a2a09970f7daca1abaf3a3ff esp32s3/src/lib.rs
    digest = "11c977da5e7d3ebdfa3d40f9ebc662e5f2e2f5b349011fc1cf5e39b05f5f1c58"
    check(sha256(path.read_bytes()).hexdigest() == digest, "unexpected esp-pacs source")
    for block in pac.BLOCKS:
        name = "DMA" if block == "GDMA" else block
        match = re.search(rf"pub type {name} = crate::Periph<\w+::RegisterBlock, (0x[\da-f_]+)>;",
                          path.read_text())
        check(match and int(match[1], 16) == symbols[f"PAC_{block}_BASE"], f"base for {block}")
    print(f"Matched {len(pac.BLOCKS)} ESP32-S3 base addresses against esp-pacs")


def blood(symbols):
    with TemporaryDirectory() as tmp:
        source = Path(tmp) / "source"
        source.mkdir()
        for path in pac.OUTPUT.parent.glob("*.blood"):
            shutil.copyfile(path, source / path.name)
        lines = ["namespace esp32s3_hal", 'test "read every register constant" {']
        lines.extend(f"    assert {key} == 0x{value:08x}u32" for key, value in symbols.items())
        (source / "pac_tests.blood").write_text("\n".join(lines) + "\n}\n")
        subprocess.run([ROOT / "tools/build-library.sh", "host", "esp32s3_hal",
                        source, Path(tmp) / "out"], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--headers", type=Path, help="ESP-IDF 6.0.2 root")
    parser.add_argument("--esp-pacs", type=Path, help="esp-pacs esp32s3/src/lib.rs")
    parser.add_argument("--blood", action="store_true", help="reference all constants on the host")
    args = parser.parse_args()
    values = offline()
    if args.headers:
        headers(args.headers, values)
    if args.esp_pacs:
        rust(args.esp_pacs, values)
    if args.blood:
        blood(values)
