# Build a Blood library on Apple Silicon

Use Bash on macOS arm64. The tested setup uses Apple Clang 17, Python 3.12.11,
CMake 4.0.2, Ninja 1.12.1, and Git. Keep several GB free outside the checkout
for toolchains and build caches. Initial installation needs network access.

For standalone ROM boot, follow the [QEMU guide](standalone.md). The IDF path below remains available for Watcher.

## Test the SDK

For host tests, install Blood 0.0.27 in the cache as described below. You
only need the host compiler and a working `cc`. Run `./tests/check-sdk.sh host`
from the SDK root. Look for `Host C -> Blood -> C callback passed`.
The [C harness](../tests/abi/host.c) checks five signed inputs, including
both 32-bit limits. It counts callbacks and checks the trap status and result.
The fixture uses a C harness and declares no separate Blood unit tests.

For ESP32-S3, install the additional tools below. Return to the SDK root.

```bash
./tools/bootstrap-compiler.sh
source "$HOME/Library/Caches/esp-blood-dev/idf/env.sh"
./tests/check-sdk.sh esp32s3
```

The target check expects an Xtensa archive with an exported `roundtrip_echo`
and a reference to `sdk_echo`. It stops before firmware linking and device access.
The [demos repository](https://github.com/esp-blood/demos) owns firmware checks.

For ESP32-S3 peripheral drivers, use the [HAL build](hal.md#build-and-check).
It includes the Xtensa register access functions. The optional native
profile can link without activating ESP-IDF.

## Compile a package

Run `tools/build-library.sh <host|esp32s3> <package> <source-directory> <output-directory>`.
Use a standalone package with a `package.blood` manifest and sibling `.blood`
files. The package name must be an identifier. Use a new or empty output
directory. Each build runs offline with an isolated compiler database.
For host builds the tool also checks the package, runs lint, and runs declared tests.

```bash
out=$(mktemp -d)
./tools/build-library.sh esp32s3 roundtrip tests/abi "$out"
export ESP_BLOOD_LIB_DIR="$out"
export ESP_BLOOD_ROOT="$PWD"
```

## Link an IDF component

After `idf_component_register(...)` in your component's `CMakeLists.txt`, import
the archive and expose the generated include directory to that component.

```cmake
include("$ENV{ESP_BLOOD_ROOT}/esp-idf/blood.cmake")
esp_blood_link(${COMPONENT_LIB} roundtrip "$ENV{ESP_BLOOD_LIB_DIR}")
```

Include `roundtrip.h` in your C source. Implement `int32_t sdk_echo(int32_t value)`
in the same firmware. The Blood export `roundtrip_echo` forwards its argument to
that callback. Use the header and archive from the same target build. Review
TLS usage and budget all task stacks before running on a device.

## Prepare a clean cache

Use the following steps only on a fresh cache. The same `ESP_BLOOD_CACHE`
must apply to all steps. Set it to another absolute path to isolate experiments.
The shell exits on an invalid digest.

```bash
set -eo pipefail
export ESP_BLOOD_CACHE="$HOME/Library/Caches/esp-blood-dev"
cache=$ESP_BLOOD_CACHE
mkdir -p "$cache"
cd "$cache"
mkdir blood-host
curl -fL --retry 3 https://github.com/anomalyco/blood/releases/download/v0.0.27/blood-0.0.27-macos-arm64.tar.gz -o host.tar.gz
echo 'cc95dee3f8a31e936fe7514a99278d6b0498cbb72079a117b37cb08515e1ce2a  host.tar.gz' | shasum -a 256 -c -
tar -xzf host.tar.gz -C blood-host
./blood-host/blood --version
```

For host-only tests, stop here and return to the SDK root. For ESP32-S3, continue
in the cache directory and install Espressif LLVM.

```bash
test ! -e esp-clang || exit 1
curl -fL --retry 3 https://github.com/espressif/llvm-project/releases/download/esp-20.1.1_20250829/clang-esp-20.1.1_20250829-aarch64-apple-darwin.tar.xz -o clang.tar.xz
echo '85ff833a326593df376010a2aa18d6aa444f239c1dfed604e13502d00c19db30  clang.tar.xz' | shasum -a 256 -c -
tar -xf clang.tar.xz
./esp-clang/bin/clang --version
```

For ESP-IDF builds only, continue here. Use the real Python 3.12 binary directory on `PATH`. The installed IDF
environment records absolute paths. Reinstall it if the cache moves.

```bash
mkdir "$cache/idf"
cd "$cache/idf"
python3 -c 'import sys; assert sys.version_info[:2] == (3, 12)'
export IDF_TOOLS_PATH="$PWD/tools"
curl -fL --retry 3 https://github.com/espressif/esp-idf/releases/download/v6.0.2/esp-idf-v6.0.2.zip -o esp-idf-v6.0.2.zip
echo '2e4f32942e2eb0860b1adbab466e89568776519754c9a5df44dca0a9ef6bfaec  esp-idf-v6.0.2.zip' | shasum -a 256 -c -
/usr/bin/tar -xf esp-idf-v6.0.2.zip
test "$(git -C esp-idf-v6.0.2 rev-parse HEAD)" = 7101770dc6db2667b3c477cc31365dd1acd6db4e
bash esp-idf-v6.0.2/install.sh esp32s3
cat > env.sh <<'ENV'
base="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export IDF_TOOLS_PATH="$base/tools"
export IDF_COMPONENT_CACHE_PATH="$base/components-cache"
export IDF_PYTHON_ENV_PATH="$IDF_TOOLS_PATH/python_env/idf6.0_py3.12_env"
export PATH="$IDF_PYTHON_ENV_PATH/bin:$PATH"
. "$base/esp-idf-v6.0.2/export.sh" || return 1
unset base
ENV
. ./env.sh
idf.py --version
xtensa-esp-elf-gcc --version
```

Return to the SDK root and run the target checks above.
`bootstrap-compiler.sh` verifies the pinned community source and upstream
0.0.25 seed archives before building a compiler and matching standard store.
It checks the revision, compiler, and store index on reuse. Keep the upstream
0.0.27 host compiler separate. The experimental compiler reports 0.0.25.
See [compiler provenance](licensing.md) for the source URLs.

The [Python environment snapshot](idf-python-macos-arm64.txt) records the
resolved packages. The IDF installer uses version ranges. Compare the snapshot
with `python -m pip freeze` in the activated environment when reproducing a build.
If the SDK or compiler check fails, preserve the output and use a clean cache.
