#!/bin/bash
# svad for Android: ./build-svad-android.sh [arm64-v8a|armeabi-v7a|x86_64] [Release|Debug]  (ANDROID_NDK or ANDROID_NDK_HOME)
#   ->  libs/android/<abi>/<release|debug>/libsvad.so   (16 KB page aligned)
set -e
source "$(dirname "$0")/common.sh"
ABI="${1:-arm64-v8a}"; BUILD_TYPE="${2:-Release}"
NDK="${ANDROID_NDK:-$ANDROID_NDK_HOME}"; [ -d "$NDK" ] || { echo "set ANDROID_NDK"; exit 1; }
BUILD_DIR="$SVAD_DIR/build-android-$ABI"
cmake -S "$SVAD_SRC" -B "$BUILD_DIR" "${SVAD_CMAKE_COMMON[@]}" -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI="$ABI" -DANDROID_PLATFORM=android-26 \
    -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384"
cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" --target svad -j 8
SRC=$(find "$BUILD_DIR" -name "libsvad.so" -type f | head -1)
OUT="$SVAD_DIR/libs/android/$ABI/$(lower "$BUILD_TYPE")"
mkdir -p "$OUT"; cp "$SRC" "$OUT/libsvad.so"
READELF=$(find "$NDK/toolchains/llvm/prebuilt" -name llvm-readelf | head -1)
echo "$OUT/libsvad.so: LOAD alignment $("$READELF" -l "$OUT/libsvad.so" | awk '/LOAD/ {print $NF; exit}'), SONAME $("$READELF" -d "$OUT/libsvad.so" | awk '/SONAME/ {print $NF}')"
