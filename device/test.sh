#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
sdk="${RAIN_SDK:-$HOME/esp/mosaico}"
inc=("-I$sdk/idf/components/esp_common/include" -I.. -Imain -I../out/device/host)
for module in mgr joystick key_array interact; do
    inc+=("-I$sdk/bsp/components/mosaico_module_$module/include")
done
mkdir -p ../out/device/host
printf "// Host test only.\n" > ../out/device/host/sdkconfig.h
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O1 "${inc[@]}" \
    -fsanitize=address,undefined -fno-omit-frame-pointer test.cpp -o ../out/device/port-test
../out/device/port-test
cd ..
"${CXX:-c++}" -std=c++17 -DRAIN_TOUCH=1 -I. -O1 -g \
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
    device/play.cpp core/*.cpp art/*.cpp -o out/device/game-test
out/device/game-test
