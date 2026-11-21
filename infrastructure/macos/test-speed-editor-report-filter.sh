#!/bin/bash
# SPDX-License-Identifier: MIT
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
output="$root/build/macos/speed-editor-report-filter-tests"
mkdir -p "$(dirname "$output")"
xcrun clang++ -std=c++17 -O2 -Wall -Wextra -Werror \
    "$root/tests/core/input-customization/speed-editor-report-filter-tests.cpp" -o "$output"
"$output" "$root/tests/core/input-customization/report-filter/captured-reports.txt"
