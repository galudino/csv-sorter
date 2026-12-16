#!/usr/bin/env bash
#
# Build a preset and run its tests.
#
#   scripts/test.sh [preset] [ctest arguments...]
#
#   scripts/test.sh                        # debug
#   scripts/test.sh asan-ubsan             # with AddressSanitizer and UBSan
#   scripts/test.sh debug -R csv_table     # only tests whose names match
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

preset="${1:-debug}"
shift || true

build_preset "$preset"

cd "$REPO_ROOT"
ctest --preset "$preset" "$@"
