#!/bin/bash
# Regenerate bindings/csharp/SVad.cs (needs python3 + clang).
set -e
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
python3 "$DIR/sokol/bindgen/gen_svad.py" 2>&1 | grep -v "^Checking override\|^Applying override"
rm -rf "$DIR/sokol/bindgen/__pycache__" "$DIR"/sokol/bindgen/*.json
