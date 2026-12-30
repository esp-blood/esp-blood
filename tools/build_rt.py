#!/usr/bin/env python3
"""Build a single-stage ESP32-S3 image with a windowed Blood entry."""
import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
RT = ROOT / "esp-rt/esp32s3"
CC = "xtensa-esp32s3-elf-gcc"


def run(*args):
    subprocess.run(args, check=True)


def compile_inputs(package, source, work):
    if not re.fullmatch(r"[a-zA-Z_]\w*", package, re.ASCII):
        raise ValueError("invalid Blood package")
    version = subprocess.check_output(["esptool", "version"], text=True).splitlines()
    if not version or version[-1] != "5.7.0":
        raise ValueError("expected standalone esptool 5.7.0")
    run(sys.executable, ROOT / "esp-pac/generate.py", "--check")
    run(ROOT / "tools/build-library.sh", "esp32s3", package, source, work / "app")
    run(ROOT / "tools/build-hal.sh", "esp32s3", work / "hal", "--native")
    run(CC, "-c", RT / "start.S", "-o", work / "start.o")
    return (work / "start.o", work / f"app/lib{package}.a", work / "hal/libesp32s3_hal.a")


def link(inputs, work, *extra):
    start, application, hal = inputs
    elf, image = work / "image.elf", work / "image.bin"
    run(CC, "-nostdlib", "-static", "-Wl,--gc-sections,--fatal-warnings",
        "-T", RT / "ram.ld", start, *extra, application, hal, "-o", elf)
    run("xtensa-esp-elf-size", elf)
    # Espressif esptool v5.7.0. Match the disposable QEMU flash, independent of board settings.
    run("esptool", "--chip", "esp32s3", "elf2image", "--flash-mode", "dio",
        "--flash-freq", "40m", "--flash-size", "4MB", "-o", image, elf)
    return elf, image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=["esp32s3"])
    parser.add_argument("package")
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if any(args.output.iterdir()):
        parser.error("expected an empty output directory")
    with TemporaryDirectory() as directory:
        work = Path(directory)
        inputs = compile_inputs(args.package, args.source, work)
        elf, image = link(inputs, work)
        run(sys.executable, ROOT / "tools/verify_rt.py", elf, image)
        for path in (elf, image):
            shutil.copyfile(path, args.output / path.name)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"build-rt: {error}")
