#!/usr/bin/env sh
set -eu

cd "$(dirname "$0")"
mkdir -p build
CXX=${CXX:-c++}

"$CXX" -std=c++17 -pthread -O2 -Wall -Wextra -Wpedantic -Iinclude \
    src/math.cpp src/framebuffer.cpp src/rasterizer.cpp \
    examples/cube.cpp -o build/renzy_cube

"$CXX" -std=c++17 -pthread -O2 -Wall -Wextra -Wpedantic -Iinclude \
    src/math.cpp src/framebuffer.cpp src/rasterizer.cpp \
    tests/renderer_tests.cpp -o build/renderer_tests

(cd build && ./renderer_tests)
