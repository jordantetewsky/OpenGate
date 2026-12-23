#!/bin/bash
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1 UNBOUND_TEST_HEADLESS=1 \
UNBOUND_TEST_NAME=keyboard-chord-tests UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/keyboard-chord-tests.cpp" \
UNBOUND_TEST_MOC_HEADER="$root/tests/platforms/macos/keyboard-layer-fixture.h" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
