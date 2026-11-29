#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
repo_root="$(cd "$(dirname "$0")/../.." && pwd)"
build_dir="$repo_root/build/macos/speed-editor-native-frame-abi-tests"
mkdir -p "$build_dir"
for optimization in 0 2; do
    executable="$build_dir/native-frame-abi-O$optimization"
    xcrun clang++ -arch arm64 -std=c++17 "-O$optimization" -Wall -Wextra -Werror -pthread \
        "$repo_root/tests/platforms/macos/speed-editor-native-frame-abi-tests.cpp" \
        -o "$executable"
    printf 'ARM64 -O%s: ' "$optimization"
    "$executable"
done
