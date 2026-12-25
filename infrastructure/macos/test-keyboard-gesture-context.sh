#!/bin/bash
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1 UNBOUND_TEST_HEADLESS=1 \
UNBOUND_TEST_NAME=keyboard-gesture-context-tests \
UNBOUND_TEST_MOC_HEADER="$root/tests/core/colors/markermenuaction.h" \
UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/keyboard-gesture-context-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
