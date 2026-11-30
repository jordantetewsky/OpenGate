#!/bin/bash
# SPDX-License-Identifier: MIT
set -eu
root="$(cd "$(dirname "$0")/../.." && pwd)"
OPENGATE_TEST_RETAINED_PRESETS=1 bash "$root/infrastructure/macos/test-native-entry-flow.sh" "$@"
