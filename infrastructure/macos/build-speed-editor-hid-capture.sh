#!/bin/bash
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
output="${1:-$root/build/macos/speed-editor-hid-capture}"
mkdir -p "$(dirname "$output")"
xcrun clang++ -std=c++17 -O2 -Wall -Wextra -Werror \
    "$root/infrastructure/macos/speed-editor-hid-capture.cpp" \
    -framework IOKit -framework CoreFoundation -o "$output"
echo "$output"
