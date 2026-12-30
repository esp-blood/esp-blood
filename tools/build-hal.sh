#!/bin/bash
# Package Blood GPIO with its Xtensa register access primitives.
set -euo pipefail

if [[ $# != 2 || $1 != esp32s3 ]]; then
    echo "usage: $0 esp32s3 <output-directory>" >&2
    exit 2
fi
root=$(cd "$(dirname "$0")/.." && pwd)
src=$root/esp-hal/esp32s3
mkdir -p "$2"
out=$(cd "$2" && pwd)
if [[ -n $(ls -A "$out") ]]; then
    echo "build-hal: expected an empty output directory" >&2
    exit 1
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export COPYFILE_DISABLE=1
"$root/tools/build-library.sh" esp32s3 esp32s3_gpio "$src" "$work"
xtensa-esp32s3-elf-gcc -c "$src/mmio.S" -o "$work/mmio.o"
xtensa-esp-elf-ar rcs "$work/libesp32s3_gpio.a" "$work/mmio.o"
cp "$work/libesp32s3_gpio.a" "$work/esp32s3_gpio.h" "$out/"
