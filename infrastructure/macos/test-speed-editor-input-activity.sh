#!/bin/bash
# SPDX-License-Identifier: MIT
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
output="$root/build/macos/speed-editor-input-activity-tests"
mkdir -p "$(dirname "$output")"
clang++ -std=c++17 -Wall -Wextra -Werror "$root/tests/core/input-customization/speed-editor-input-activity-tests.cpp" -o "$output"
"$output"
