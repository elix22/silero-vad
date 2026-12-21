# Shared settings for the svad library builds (sourced by build-svad-*.sh).
SVAD_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SVAD_SRC="$SVAD_DIR/sokol"
SVAD_CMAKE_COMMON=(-DBUILD_SHARED_LIBS=ON -DCMAKE_PLATFORM_NO_VERSIONED_SONAME=ON)
lower() { echo "$1" | tr '[:upper:]' '[:lower:]'; }
