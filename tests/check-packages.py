#!/usr/bin/env python3
"""Test the standalone services and native Watcher BSP without any devices."""
import argparse
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tests/rt")]
from build_rt import compile_inputs, hal_imports, link, run
from qemu import check
from watcher_panel import BOARD, stage, startup

SERVICES = ("esp-alloc", "esp-rtos", "esp-println")
TEST = ROOT / "tests/boards/sensecap-watcher"
BUILD = ROOT / "tools/build-library.sh"
FLAGS = ("-std=c11", "-Wall", "-Wextra", "-Werror",
         "-fsanitize=undefined", "-fno-sanitize-recover=undefined")


def isolate_hal(directory):
    # Each Blood host archive contains its own compiler runtime. Only the
    # peripheral entries may cross this boundary. Keep MMIO imports external.
    lib = directory / "libesp32s3_hal.a"
    obj = directory / "hal.o"
    if sys.platform == "darwin":
        symbols = subprocess.check_output(["nm", "-gU", lib], text=True)
        api = directory / "exports"
        api.write_text("".join(name + "\n" for name in
                               re.findall(r" (_esp32s3_\w+)$", symbols, re.M)))
        run("cc", "-nostdlib", "-r", "-Wl,-all_load", lib, "-o", obj)
        run("nmedit", "-s", api, obj)
    else:
        run("cc", "-nostdlib", "-r", "-Wl,--whole-archive", lib,
            "-Wl,--no-whole-archive", "-o", obj)
        run("objcopy", "-w", "-G", "esp32s3_*", obj)
    return obj


def host(work, panel_source):
    for name in SERVICES:
        package = name.replace("-", "_")
        out = work / name
        run(BUILD, "host", package, ROOT / name, out)
        run("cc", *FLAGS, "-I", out, ROOT / "tests" / name / "host.c",
            out / f"lib{package}.a", "-o", out / "host")
        run(out / "host")

    hal = work / "hal"
    run(BUILD, "host", "esp32s3_hal", ROOT / "esp-hal/esp32s3", hal)
    obj = isolate_hal(hal)
    header = hal / "esp32s3_hal.h"
    hal_imports(ROOT / "esp-println", header)
    # Reject a changed argument type, even if the C linker would accept it.
    drifted = work / "wrong.h"
    drifted.write_text(header.read_text().replace("esp32s3_gpio_read(int32_t",
                                                 "esp32s3_gpio_read(uint32_t"))
    try:
        hal_imports(BOARD, drifted)
    except ValueError as error:
        if "esp32s3_gpio_read" not in str(error):
            raise
    else:
        raise ValueError("bad BSP/HAL signature accepted")

    src, flags = BOARD, ["-DWATCHER_PANEL_TEST"]
    if panel_source:
        src = work / "staged"
        stage(panel_source, src)
        flags.append("-DWATCHER_PANEL_INIT_TEST")
        bad = work / "unverified.c"
        bad.write_bytes(panel_source.read_bytes() + b" ")
        try:
            stage(bad, work / "invalid")
        except ValueError:
            pass
        else:
            raise ValueError("changed panel source accepted")
    hal_imports(src, header)
    out = work / "watcher"
    run(BUILD, "host", "watcher", src, out)
    run("cc", *FLAGS, *flags, "-I", out, TEST / "host.c", TEST / "panel.c", TEST / "touch.c",
        TEST / "battery.c", TEST / "audio.c", TEST / "mic.c", TEST / "recovery.c",
        out / "libwatcher.a", "-o", out / "host")
    run(out / "host")
    run("cc", *FLAGS, "-I", out, "-I", hal, TEST / "integration.c",
        out / "libwatcher.a", obj, "-o", out / "integration")
    run(out / "integration")


def target(work, panel_source):
    packages = (*SERVICES, "watcher")
    start_object, app, *libraries = compile_inputs(
        "services", ROOT / "tests/rt/services", work, packages, panel_source)
    run(BUILD, "esp32s3", "board_probe", TEST / "probe", work / "probe")
    probe = work / "probe/libboard_probe.a"
    for name, archive, selected, marker in (
        ("services", app, SERVICES, b"TASK 2 WAKE 00000001 OK\r\n"),
        ("watcher", probe, ("watcher", "esp-println"), b"WATCHER BSP OK\r\n"),
    ):
        # Force even the uncalled entries into the ELF. Only pure BSP logic
        # and the UART run in the Watcher probe. No pad or power handoff.
        exports = []
        for package in selected:
            stem = package.replace("-", "_")
            header = work / stem / f"{stem}.h"
            exports.extend(re.findall(r"^extern \w+ (\w+)\(", header.read_text(), re.M))
        out = work / f"{name}-image"
        out.mkdir()
        elf, image = link((start_object, archive, *libraries), out,
                          *(f"-Wl,-u,{symbol}" for symbol in exports))
        symbols = subprocess.check_output(["xtensa-esp-elf-nm", "-g", elf], text=True)
        live = {line.split()[-1] for line in symbols.splitlines() if line.strip()}
        if not set(exports) <= live or live & {"entry_roots", "probe_anchor", "services_anchor"}:
            raise ValueError(f"incorrect {name} entries")
        if ("esp_alloc_region" in live) != (name == "services"):
            raise ValueError("unexpected heap lifetime")
        run(sys.executable, ROOT / "tools/verify_rt.py", elf, image)
        if panel_source:
            records = startup(panel_source)
            expected = 1 if name == "watcher" else 0
            if image.read_bytes().count(records) != expected:
                raise ValueError(f"unexpected panel table content in {name}")
        check(elf, image, out, marker)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", choices=("host", "esp32s3"))
    parser.add_argument("--panel-source", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory() as temp:
        action = host if args.profile == "host" else target
        action(Path(temp), args.panel_source)
