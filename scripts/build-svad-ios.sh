#!/bin/bash
# svad for iOS (device): ./build-svad-ios.sh [Release|Debug]  ->  libs/ios/<release|debug>/svad.framework
set -e
source "$(dirname "$0")/common.sh"
BUILD_TYPE="${1:-Release}"
BUILD_DIR="$SVAD_DIR/build-ios"
rm -rf "$BUILD_DIR"
cmake -S "$SVAD_SRC" -B "$BUILD_DIR" -G Xcode "${SVAD_CMAKE_COMMON[@]}" -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 \
    -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED=NO -DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM=""
cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" --target svad
FW=$(find "$BUILD_DIR" -name "svad.framework" -type d | head -1)
[ -n "$FW" ] || { echo "svad.framework not found"; exit 1; }
OUT="$SVAD_DIR/libs/ios/$(lower "$BUILD_TYPE")"
mkdir -p "$OUT"; rm -rf "$OUT/svad.framework"; cp -R "$FW" "$OUT/svad.framework"
/usr/libexec/PlistBuddy -c "Set :MinimumOSVersion 15.0" "$OUT/svad.framework/Info.plist" 2>/dev/null \
  || /usr/libexec/PlistBuddy -c "Add :MinimumOSVersion string 15.0" "$OUT/svad.framework/Info.plist"
file "$OUT/svad.framework/svad"
