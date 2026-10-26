#!/bin/bash
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
UNBOUND_TEST_NAME=window-order-continuity-tests UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/window-order-continuity-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
