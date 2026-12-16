#!/usr/bin/env bash
#
# Configure and build a preset.
#
#   scripts/build.sh [preset]      # debug (default), release, or asan-ubsan
#   scripts/build.sh --clean [preset]
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

clean=false
if [[ "${1:-}" == "--clean" ]]; then
    clean=true
    shift
fi

preset="${1:-debug}"
check_preset "$preset"

if $clean; then
    note "removing $(relative_path "$(build_dir "$preset")")"
    rm -rf "$(build_dir "$preset")"
fi

build_preset "$preset"
