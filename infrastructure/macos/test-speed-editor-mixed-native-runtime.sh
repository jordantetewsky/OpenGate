#!/bin/bash
# SPDX-License-Identifier: MIT
# Required one-assignment acceptance gate. A failure is an implementation gap,
# not an expected-success test of the old whole-button rejection policy.
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1 UNBOUND_TEST_HEADLESS=1 \
UNBOUND_TEST_NAME=speed-editor-mixed-native-runtime-tests \
UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/speed-editor-mixed-native-runtime-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
