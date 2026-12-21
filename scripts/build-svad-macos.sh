#!/bin/bash
# svad for macOS: ./build-svad-macos.sh [arm64|x86_64] [Release|Debug]  ->  libs/macos/<arm64|X64>/<release|debug>/libsvad.dylib
set -e
source "$(dirname "$0")/common.sh"
ARCH="${1:-arm64}"; BUILD_TYPE="${2:-Release}"
ARCH_DIR="$ARCH"; [ "$ARCH" = "x86_64" ] && ARCH_DIR="X64"
BUILD_DIR="$SVAD_DIR/build-macos-$ARCH"
cmake -S "$SVAD_SRC" -B "$BUILD_DIR" "${SVAD_CMAKE_COMMON[@]}" -DCMAKE_BUILD_TYPE="$BUILD_TYPE" -DCMAKE_OSX_ARCHITECTURES="$ARCH" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" --target svad -j 8
SRC=$(find "$BUILD_DIR" -name "libsvad*.dylib" -type f | head -1)
OUT="$SVAD_DIR/libs/macos/$ARCH_DIR/$(lower "$BUILD_TYPE")"
mkdir -p "$OUT"; rm -f "$OUT"/libsvad*.dylib
cp "$SRC" "$OUT/libsvad.dylib"
install_name_tool -id "@loader_path/libsvad.dylib" "$OUT/libsvad.dylib"
codesign --force --sign - "$OUT/libsvad.dylib"
file "$OUT/libsvad.dylib"
