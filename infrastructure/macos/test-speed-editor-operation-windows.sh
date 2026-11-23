#!/bin/bash
# SPDX-License-Identifier: MIT
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
output="$root/build/macos/speed-editor-operation-window-tests"
mkdir -p "$(dirname "$output")"
clang++ -std=c++17 -Wall -Wextra -Werror "$root/tests/core/input-customization/speed-editor-operation-window-tests.cpp" -o "$output"
"$output"
