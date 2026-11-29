#!/bin/bash
# SPDX-License-Identifier: MIT
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
UNBOUND_TEST_HEADLESS=1 UNBOUND_TEST_NAME=speed-editor-native-transport-dispatch-tests \
UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/speed-editor-native-transport-dispatch-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
