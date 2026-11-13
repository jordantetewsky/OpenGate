#!/bin/bash
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
output="$root/build/macos/speed-editor-hid-reports-tests"
mkdir -p "$(dirname "$output")"
xcrun clang++ -std=c++17 -O2 -Wall -Wextra -Werror \
    "$root/tests/core/input-customization/speed-editor-hid-reports-tests.cpp" -o "$output"
"$output"
bash "$root/infrastructure/macos/build-speed-editor-hid-capture.sh"
