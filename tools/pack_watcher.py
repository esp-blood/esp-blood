#!/usr/bin/env python3
"""Pack a tested esp-rt ELF for Watcher S3 v0.2 SPI boot. No device access."""
import argparse
import hashlib
import struct
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

sys.dont_write_bytecode = True
from verify_rt import read_elf, verify


def pack(elf, output):
    read_elf(elf, watcher=True)
    version = subprocess.check_output(["esptool", "version"], text=True).splitlines()
    if not version or version[-1] != "5.7.0":
        raise ValueError("expected standalone esptool 5.7.0")
    # Pin silicon v0.2 in both full revision fields. See ESP-IDF v6.0.2
    # components/bootloader_support/include/esp_app_format.h and docs/watcher-flash.md.
    with TemporaryDirectory() as folder:
        source, image = Path(folder) / "input.elf", Path(folder) / "watcher.bin"
        source.write_bytes(elf)
        subprocess.run([
            "esptool", "--chip", "esp32s3", "elf2image", "--flash-mode", "dio",
            "--flash-freq", "40m", "--flash-size", "32MB", "--min-rev-full", "2",
            "--max-rev-full", "2", "-o", image, source,
        ], check=True)
        binary = image.read_bytes()
    entry, count = verify(elf, binary, watcher=True)
    with output.open("xb") as stream:
        stream.write(binary)
    print(f"Watcher S3 v0.2, entry {entry:#x}, {count} RAM segments, {len(binary)} bytes")
    print(f"SHA-256 {hashlib.sha256(binary).hexdigest()}")
    print("Offset 0x0 replaces the bootloader. This tool did not access a device.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    parser.add_argument("output", type=Path, help="new binary file")
    args = parser.parse_args()
    try:
        pack(args.elf.read_bytes(), args.output)
    except (OSError, ValueError, struct.error, subprocess.CalledProcessError) as error:
        sys.exit(f"Watcher packaging failed: {error}")
