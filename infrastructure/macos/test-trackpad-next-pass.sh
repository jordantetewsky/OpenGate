#!/bin/bash
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
out="$root/build/macos/trackpad-physics-tests"
xcrun clang++ -std=c++17 -Wall -Wextra -Werror "$root/tests/core/trackpad/physics.cpp" -o "$out"
"$out"
QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1 UNBOUND_TEST_HEADLESS=1 \
UNBOUND_TEST_NAME=trackpad-preview-tests UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/trackpad-preview-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
