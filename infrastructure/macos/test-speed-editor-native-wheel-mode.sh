#!/bin/bash
# SPDX-License-Identifier: MIT
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1 UNBOUND_TEST_HEADLESS=1 \
UNBOUND_TEST_NAME=speed-editor-native-wheel-mode-tests \
UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/speed-editor-native-wheel-mode-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
