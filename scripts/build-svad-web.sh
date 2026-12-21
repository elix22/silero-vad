#!/bin/bash
# svad for the web (static, linked into the .NET WebAssembly app): ./build-svad-web.sh [Release|Debug]
#   ->  libs/emscripten/x86/<release|debug>/svad.a
# Needs emcmake on PATH (CI: setup-emsdk 3.1.56, the version .NET 10's WebAssembly runtime uses). No threads; WebAssembly SIMD on (-msimd128).
set -e
source "$(dirname "$0")/common.sh"
BUILD_TYPE="${1:-Release}"
command -v emcmake > /dev/null || { echo "emcmake not on PATH (source emsdk_env.sh)"; exit 1; }
BUILD_DIR="$SVAD_DIR/build-emscripten"
emcmake cmake -S "$SVAD_SRC" -B "$BUILD_DIR" -DBUILD_SHARED_LIBS=OFF -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build "$BUILD_DIR" --target svad -j 8
SRC=$(find "$BUILD_DIR" -name "libsvad.a" -type f | head -1)
OUT="$SVAD_DIR/libs/emscripten/x86/$(lower "$BUILD_TYPE")"
mkdir -p "$OUT"; cp "$SRC" "$OUT/svad.a"; ls -l "$OUT/svad.a"
