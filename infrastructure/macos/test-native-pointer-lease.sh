#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
repo_root="$(cd "$(dirname "$0")/../.." && pwd)"
build_dir="$repo_root/build/macos/native-pointer-lease-tests"
mkdir -p "$build_dir"
xcrun clang++ -std=c++17 -O2 -Wall -Wextra -Werror -pthread \
    -iquote "$repo_root" \
    "$repo_root/tests/platforms/macos/native-pointer-lease-tests.cpp" \
    -o "$build_dir/native-pointer-lease-tests"
"$build_dir/native-pointer-lease-tests"
