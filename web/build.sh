#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
mkdir -p web/dist

em++ -std=c++17 -O3 -fexceptions \
    -DRENZY_SINGLE_THREAD=1 -Iinclude \
    src/*.cpp web/bridge.cpp --no-entry \
    -sMODULARIZE=1 \
    -sEXPORT_NAME=RenzyModule \
    -sALLOW_MEMORY_GROWTH=1 \
    -sEXPORTED_FUNCTIONS='["_renderer_init","_renderer_frame"]' \
    -sEXPORTED_RUNTIME_METHODS=HEAPU8 \
    --preload-file assets@/assets \
    -o web/dist/renderer.js

cp web/index.html web/dist/index.html
