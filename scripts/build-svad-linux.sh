#!/bin/bash
# svad for Linux x64: ./build-svad-linux.sh [Release|Debug]  ->  libs/linux/X64/<release|debug>/libsvad.so
set -e
source "$(dirname "$0")/common.sh"
BUILD_TYPE="${1:-Release}"
BUILD_DIR="$SVAD_DIR/build-linux"
cmake -S "$SVAD_SRC" -B "$BUILD_DIR" "${SVAD_CMAKE_COMMON[@]}" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" --target svad -j "$(nproc)"
SRC=$(find "$BUILD_DIR" -name "libsvad.so" -type f | head -1)
OUT="$SVAD_DIR/libs/linux/X64/$(lower "$BUILD_TYPE")"
mkdir -p "$OUT"; cp "$SRC" "$OUT/libsvad.so"; file "$OUT/libsvad.so"
