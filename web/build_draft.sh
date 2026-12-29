#!/bin/sh
# Builds the engine for the browser draft page: ./build_draft.sh out.wasm   (needs clang, lld and libstdc++)
set -e
cd "$(dirname "$0")"
shim=$(mktemp -d); mkdir "$shim/gnu"; : > "$shim/gnu/stubs-32.h"
inc=$(ls -d /usr/include/c++/* | sort -V | tail -1); v=$(basename "$inc")
clang++ --target=wasm32 -std=c++17 -O2 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-builtin -mbulk-memory \
  -isystem "$shim" -isystem "$inc" -isystem "/usr/include/x86_64-linux-gnu/c++/$v" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include \
  -nostdlib -Wl,--no-entry -Wl,--allow-undefined -Wl,--strip-all engine_web.cpp -o "$1"
rm -r "$shim"
