# shellcheck shell=bash
#
# Shared by the scripts in this directory; source it, don't run it.
#
# Written for bash 3.2 (macOS's /bin/bash) and later: no associative arrays,
# no mapfile, no ${var,,}.
#

set -euo pipefail

# Repository root, whatever directory the script was started from.
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
readonly REPO_ROOT

# Print a message to stderr, prefixed with the script's name, and exit.
die() {
    printf '%s: %s\n' "$(basename "$0")" "$*" >&2
    exit 1
}

# Print a message to stderr, prefixed with the script's name.
note() {
    printf '%s: %s\n' "$(basename "$0")" "$*" >&2
}

# Check that a preset is one CMakePresets.json defines.
check_preset() {
    case "$1" in
    debug | release | asan-ubsan) ;;
    *) die "unknown preset '$1' (use debug, release, or asan-ubsan)" ;;
    esac
}

# Build directory of a preset.
build_dir() {
    printf '%s/build/%s' "$REPO_ROOT" "$1"
}

# Configure (if needed) and build a preset. Configuring again is cheap, and
# picks up new files and changed CMakeLists.txt.
build_preset() {
    check_preset "$1"
    (
        cd "$REPO_ROOT"
        cmake --preset "$1" >/dev/null
        cmake --build --preset "$1"
    )
}

# Local time to the millisecond, safe for file names on every platform:
# 2026-12-15__19-25-00.000 (no colons, which Windows forbids).
timestamp() {
    local now
    now="$(date '+%Y-%m-%d__%H-%M-%S.%N' 2>/dev/null || true)"

    # GNU date, and recent macOS date, know %N (nanoseconds); one call keeps
    # the seconds and the fraction consistent.
    if [[ "$now" =~ \.[0-9]{9}$ ]]; then
        printf '%s' "${now%??????}"
    elif command -v perl >/dev/null 2>&1; then
        perl -MPOSIX=strftime -MTime::HiRes=time -e \
            '$t = time; printf "%s.%03d", strftime("%Y-%m-%d__%H-%M-%S", localtime $t), ($t - int $t) * 1000'
    else
        date '+%Y-%m-%d__%H-%M-%S.000'
    fi
}

# Make text safe for a file name: anything but letters, digits, '.', '_' and
# '-' becomes '-'. "Total Profit" becomes "Total-Profit".
file_name_safe() {
    printf '%s' "$1" | LC_ALL=C tr -c 'A-Za-z0-9._-' '-'
}

# Where a sorted copy of a CSV goes:
# data/sorted/<executable>/<source name>__<column>__<timestamp>.csv
sorted_output_path() {
    local program_name="$1" source_path="$2" column_name="$3"
    local stem
    stem="$(basename "$source_path")"
    stem="${stem%.*}"

    printf '%s/data/sorted/%s/%s__%s__%s.csv' "$REPO_ROOT" "$program_name" \
        "$(file_name_safe "$stem")" "$(file_name_safe "$column_name")" "$(timestamp)"
}

# Path relative to the repository root, for messages.
relative_path() {
    printf '%s' "${1#"$REPO_ROOT"/}"
}
