#!/usr/bin/env python3
"""Build only the ESP32-S3 HAL's scalar, allocation-free entry points."""
import re
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "esp-hal/esp32s3"
PACKAGE = "esp32s3_hal"
GCC = "xtensa-esp32s3-elf-gcc"


def require(ok, message):
    if not ok:
        sys.exit(f"native HAL: {message}")


def stage(source, src, header, dest):
    # mutatrum/blood 8521d2d, compiler/llvm/signal_safe_tests.blood and
    # compiler/drive/build/targets.blood. Bare callbacks keep checked faults
    # as llvm.trap. Hidden entries must be rooted via typed @c_symbol imports.
    types = {"int32_t": "i32", "uint32_t": "u32"}
    roots, refs, prototypes = [], [], {}
    for line in header.read_text().splitlines():
        if not line.startswith("extern ") or " esp32s3_" not in line:
            continue
        decl = re.fullmatch(r"extern (u?int32_t) (esp32s3_\w+)\(([^()]*)\);", line)
        require(decl, f"unsupported declaration {line}")
        ret, name, params = decl.groups()
        args = []
        for param in [] if params == "void" else params.split(", "):
            arg = re.fullmatch(r"(u?int32_t) \w+", param)
            require(arg, f"unsupported parameter {param}")
            args.append(types[arg[1]])
        signature = f"fn({', '.join(args)}) -> {types[ret]}"
        roots.append(f'    @c_symbol("{name}") fn {name}() -> std.ffi.CFn<{signature}>')
        refs.append(f"HalRoots.{name}().raw()")
        require(name not in prototypes, f"duplicate declaration {name}")
        prototypes[name] = line
    require(prototypes, "no HAL entries")
    dest.write_text('#pragma once\n#include <stdint.h>\n#ifdef __cplusplus\nextern "C" {\n#endif\n'
                    + "\n".join(prototypes.values()) + "\n#ifdef __cplusplus\n}\n#endif\n")
    src.mkdir()
    seen = []
    for path in source.glob("*.blood"):
        body = path.read_text()
        if path.name == "package.blood":
            symbols = re.findall(r'"(\w+)"', body)
            expected = [PACKAGE, *prototypes, "esp_blood_load32", "esp_blood_store32"]
            require(sorted(symbols) == sorted(expected), "manifest and ABI differ")
            body = body.replace("symbols: [", 'symbols: ["hal_roots",', 1)
        else:
            seen.extend(re.findall(r'@export\("(\w+)"\)', body))
            body = re.sub(r'@export\("(\w+)"\)', r'@c_fn("\1", signal_safe: true)', body)
            require("@export" not in body, f"unsupported export in {path.name}")
        (src / path.name).write_text(body)
    require(sorted(seen) == sorted(prototypes), "exports differ from generated ABI")
    require(not (src / "roots.blood").exists(), "reserved roots.blood in input")
    (src / "roots.blood").write_text(
        f"namespace {PACKAGE}\nextern service HalRoots {{\n" + "\n".join(roots)
        + '\n}\n@export("hal_roots") pub fn roots() -> u64 needs { HalRoots } {\n    '
        + " | ".join(refs) + "\n}\n")
    return list(prototypes)


def run(*cmd):
    subprocess.run(cmd, check=True)


def inspect(*cmd):
    return subprocess.check_output(cmd, text=True)


def build(tmp, out):
    library = ROOT / "tools/build-library.sh"
    name = f"lib{PACKAGE}.a"
    h = f"{PACKAGE}.h"
    # Compile the same snapshot twice. The stock header defines the scalar ABI.
    source = tmp / "source"
    source.mkdir()
    for path in [*SOURCE.glob("*.blood"), SOURCE / "mmio.S"]:
        shutil.copyfile(path, source / path.name)
    run(library, "esp32s3", PACKAGE, source, tmp / "regular")
    exports = stage(source, tmp / "src", tmp / "regular" / h, tmp / h)
    run(library, "esp32s3", PACKAGE, tmp / "src", tmp / "bare")
    run(GCC, "-c", source / "mmio.S", "-o", tmp / "mmio.o")
    # Root every entry, let GNU ld follow live relocations, and drop only
    # the orphan symbol records it leaves after section garbage collection.
    roots = [f"-Wl,-u,{n}" for n in exports]
    run(GCC, "-nostdlib", "-r", "-Wl,--gc-sections", *roots,
        tmp / "bare" / name, "-o", tmp / "live.o")
    run("xtensa-esp-elf-objcopy", "--strip-unneeded", tmp / "live.o", tmp / "hal.o")
    unmapped = inspect("xtensa-esp-elf-nm", "-u", tmp / "hal.o").splitlines()
    require(sorted(row.split()[-1] for row in unmapped) == ["esp_blood_load32", "esp_blood_store32"],
            f"expected only load and store callbacks, got {unmapped}")
    run("xtensa-esp-elf-ar", "rcs", tmp / name, tmp / "hal.o", tmp / "mmio.o")
    run(GCC, "-nostdlib", "-r", *roots, tmp / name, "-o", tmp / "check.o")
    symbols = inspect("xtensa-esp-elf-nm", "-g", tmp / "check.o")
    actual = set(re.findall(r"^\w+ T (\w+)$", symbols, re.M))
    require(actual == set(exports) | {"esp_blood_load32", "esp_blood_store32"},
            "missing or unexpected HAL code symbols")
    imports = inspect("xtensa-esp-elf-nm", "-u", tmp / "check.o").strip()
    require(not imports, f"runtime import\n{imports}")
    sections = inspect("xtensa-esp-elf-readelf", "-SW", tmp / "check.o")
    require(not re.search(r"\s[A-Z]*T[A-Z]*\s+\d+\s+\d+\s+\d+\s*$", sections, re.M), "TLS dependency")
    # A relocatable object alone cannot demonstrate a closed link.
    run(GCC, "-nostdlib", f"-Wl,-e,{exports[0]}", *roots, tmp / name, "-o", tmp / "check.elf")
    require(not inspect("xtensa-esp-elf-nm", "-u", tmp / "check.elf").strip(), "unresolved ELF symbol")
    segments = inspect("xtensa-esp-elf-readelf", "-lW", tmp / "check.elf")
    require(not re.search(r"^\s*TLS\s", segments, re.M), "unexpected TLS segment")
    for filename in (name, h):
        (out / filename).write_bytes((tmp / filename).read_bytes())
    print(f"Native HAL: {len(exports)} entries, no TLS or runtime imports")


if __name__ == "__main__":
    require(len(sys.argv) == 2, "expected an empty output directory")
    output = Path(sys.argv[1]).resolve()
    output.mkdir(parents=True, exist_ok=True)
    require(not any(output.iterdir()), "expected an empty output directory")
    try:
        with TemporaryDirectory() as temp:
            build(Path(temp), output)
    except (OSError, subprocess.CalledProcessError) as error:
        sys.exit(f"native HAL: {error}")
