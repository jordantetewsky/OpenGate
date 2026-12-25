#!/bin/bash
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
if [[ "${OPENGATE_TEST_PAIRED_EDIT:-0}" == 1 && "$(uname -m)" == arm64 ]]; then
    export OPENGATE_EXPERIMENTAL_INPUT_CUSTOMIZATION=1
fi
QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1 UNBOUND_TEST_HEADLESS=1 UNBOUND_TEST_NAME=opengate-first-open-tests UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/opengate-first-open-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
