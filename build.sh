#!/bin/sh
# Builds s2c on Linux (or macOS) with the system C compiler, CMake and Ninja
# (or Make). Needs SDL2 development files, e.g. on Debian/Ubuntu:
#   sudo apt install build-essential cmake ninja-build python3 libsdl2-dev
# and a built s2disasm checkout next to this folder (or S2DISASM_DIR set).
set -e
here=$(cd "$(dirname "$0")" && pwd)
gen=
command -v ninja >/dev/null 2>&1 && gen="-G Ninja"
extra=
[ -n "$S2DISASM_DIR" ] && extra="-DS2DISASM_DIR=$S2DISASM_DIR"
cmake -S "$here" -B "$here/build-linux" $gen -DCMAKE_BUILD_TYPE=RelWithDebInfo $extra
cmake --build "$here/build-linux"
