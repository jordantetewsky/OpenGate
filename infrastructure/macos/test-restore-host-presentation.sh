#!/bin/bash
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
hidden=1
if [[ "${OPENGATE_TEST_DISPLAYED_RESTORE:-0}" == 1 ]]; then
    hidden=0; unset QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM
else
    export QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1
fi
UNBOUND_TEST_HEADLESS="$hidden" UNBOUND_TEST_NAME=restore-host-presentation-tests UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/restore-host-presentation-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
