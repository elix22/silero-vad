#!/bin/bash
# Build every svad library this machine can (CI builds them all: .github/workflows/build-libs.yml).
set -e
D="$(dirname "$0")"
case "$(uname -s)" in
    Darwin*) "$D/build-svad-macos.sh" arm64; "$D/build-svad-macos.sh" x86_64; "$D/build-svad-ios.sh" ;;
    Linux*)  "$D/build-svad-linux.sh" ;;
esac
if [ -n "$ANDROID_NDK$ANDROID_NDK_HOME" ]; then "$D/build-svad-android-all.sh"; fi
if command -v emcmake > /dev/null; then "$D/build-svad-web.sh"; fi
