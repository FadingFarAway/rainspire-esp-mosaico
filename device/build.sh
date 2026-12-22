#!/bin/bash
# Offline build only. No serial detection, programming or installation.
set -euo pipefail
cd "$(dirname "$0")"
export RAIN_GAME="$(cd .. && pwd)"
export RAIN_SDK="${RAIN_SDK:-$HOME/esp/mosaico}"
out="$RAIN_GAME/out/device"
if [[ ! -s "$RAIN_GAME/assets/rain.bin" ]]; then
    echo "Missing assets/rain.bin. Build the game assets first." >&2
    exit 1
fi
mkdir -p "$out/components" "$out/build"
if [[ -z "${RAIN_COMPONENTS:-}" ]]; then
    export RAIN_COMPONENTS="$out/managed_components"
    python3 stage_components.py "$RAIN_COMPONENTS"
fi
export PYTHONDONTWRITEBYTECODE=1
export IDF_PATH="$RAIN_SDK/idf" IDF_TOOLS_PATH="$RAIN_SDK/esp-tools"
export IDF_PYTHON_ENV_PATH="$RAIN_SDK/env" IDF_SKIP_CHECK_SUBMODULES=1
export ESP_IRIS_PYTHON="$RAIN_SDK/.venv/bin/python" IDF_COMPONENT_MANAGER=1
export IDF_COMPONENT_STORAGE_URL="file://$out/components"
export IDF_COMPONENT_CACHE_PATH="$out/cache"
export CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-6}"
unset PYTHONPATH
source "$RAIN_SDK/idfexport.sh"
export PATH="$IDF_PYTHON_ENV_PATH/bin:$IDF_PATH/tools:$PATH"
idf.py --preview -B "$out/build" -DIDF_TARGET=esp32s31 system-update-bundle

build="$out/build"
python "$IDF_PATH/components/partition_table/check_sizes.py" partition --type app --subtype ota_0 \
    "$build/partition_table/partition-table.bin" "$build/rainspire.bin"
mkdir -p "$build/checked"
cp "$build/rainspire.bin" "$build/checked/"
cp "$build/rainspire-system-update.irisfw" "$build/checked/rainspire.irisfw"
python verify.py --folder "$build/checked" --assets "$RAIN_GAME/assets/rain.bin"
mv "$build/checked/rainspire.bin" "$build/checked/rainspire.irisfw" "$out/"
