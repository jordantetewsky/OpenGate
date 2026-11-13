#!/bin/bash
# SPDX-License-Identifier: MIT
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM=1 UNBOUND_TEST_HEADLESS=1 \
UNBOUND_TEST_NAME=native-command-descriptors-tests \
UNBOUND_TEST_SOURCE="$root/tests/platforms/macos/native-command-descriptors-tests.cpp" \
    bash "$root/infrastructure/macos/test-panel-sessions.sh" "$@"
