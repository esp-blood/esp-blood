#!/bin/bash
set -euo pipefail

if [[ $# != 1 || ( $1 != host && $1 != esp32s3 ) ]]; then
    echo "usage: $0 host|esp32s3" >&2
    exit 2
fi

root=$(cd "$(dirname "$0")/.." && pwd)
src=$root/esp-hal/esp32s3
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [[ $1 == host ]]; then
    "$root/tools/build-library.sh" host esp32s3_gpio "$src" "$tmp"
    cc -std=c11 -Wall -Wextra -Werror -I "$tmp" "$root/tests/hal/gpio.c" \
        "$tmp/libesp32s3_gpio.a" -o "$tmp/test"
    "$tmp/test"
    exit 0
fi

# Use the packaged archive just as a caller would. Force both exports into
# the test object without supplying any MMIO or GPIO driver at link time.
"$root/tools/build-hal.sh" esp32s3 "$tmp"
cd "$tmp"
xtensa-esp32s3-elf-gcc -nostdlib -r \
    -Wl,--gc-sections,-u,esp32s3_gpio_read,-u,esp32s3_gpio_write \
    libesp32s3_gpio.a -o gpio.o
xtensa-esp-elf-readelf -h gpio.o > header
grep -q 'Machine:.*Xtensa' header
grep -q 'Data:.*little endian' header
xtensa-esp-elf-nm -g --defined-only gpio.o > symbols
for symbol in esp32s3_gpio_read esp32s3_gpio_write esp_blood_load32 esp_blood_store32; do
    grep -E " T $symbol$" symbols
done

# The pinned Blood runtime still needs allocation, libc and atomic support.
# Reject unexpected dependencies (including unresolved HAL entry points).
xtensa-esp-elf-nm -u gpio.o | awk '{print $NF}' > imports
if grep -Ev '^(__atomic_store_8|_exit|free|heap_caps_get_allocated_size|malloc|memalign|memcpy|memset|posix_memalign|strlen)$' imports; then
    echo "Unexpected GPIO object dependencies" >&2
    exit 1
fi
echo "Runtime imports: $(paste -sd ' ' imports)"

# ESP-IDF v6.0.2 components/soc/esp32s3/register/soc/{gpio_reg,reg_base}.h.
# The pinned compiler materializes both input addresses and computes the
# set/clear offset from the GPIO base. The host checks every final address.
xtensa-esp-elf-objdump -dr libesp32s3_gpio.a > driver
for suffix in 00 3c 40; do
    grep -Eq "[[:space:]]600040$suffix[[:space:]]" driver
done
grep -Eq 'R_XTENSA_32[[:space:]]+esp_blood_load32$' driver
grep -Eq 'R_XTENSA_32[[:space:]]+esp_blood_store32$' driver

# Each primitive issues exactly one ordered access, no read-modify-write.
xtensa-esp-elf-ar p libesp32s3_gpio.a mmio.o > mmio.o
xtensa-esp-elf-objdump -d mmio.o | awk '
    /<esp_blood_/ {print $2}
    $1 ~ /^[0-9a-f]+:$/ {print $3 (NF > 3 ? " " $4 $5 $6 : "")}
' > instructions
diff -u - instructions <<'EXPECTED'
<esp_blood_load32>:
entry a1,32
memw
l32i.n a2,a2,0
retw.n
<esp_blood_store32>:
entry a1,32
memw
s32i.n a3,a2,0
retw.n
EXPECTED
echo "ESP32-S3 GPIO register literals, instructions and relocatable link passed"
