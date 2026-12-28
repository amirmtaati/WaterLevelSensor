#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT

cxx=${CXX:-g++}
"$cxx" -std=c++11 -Wall -Wextra -Werror -Iinclude \
    src/calibration.cpp test/calibration.cpp -o "$build/calibration"
"$build/calibration"

"$cxx" -std=c++11 -Wall -Wextra -Werror -Iinclude -Itest/fakes \
    src/*.cpp test/firmware.cpp -o "$build/firmware"
"$build/firmware"
"$build/firmware" no-screen
"$build/firmware" bus-fault
"$build/firmware" wet-boot
"$build/firmware" unstable-boot
