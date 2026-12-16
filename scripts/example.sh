#!/usr/bin/env bash
#
# Build and run one of the programs in examples/.
#
#   scripts/example.sh read_records <file.csv> [chunk_size]
#   scripts/example.sh sort_file <file.csv> <column>
#   scripts/example.sh custom_dialect
#   scripts/example.sh text_buffer_basics
#
# Set PRESET to run another build (default: debug). sort_file's output goes to
# data/sorted/sort_file/<file>__<column>__<timestamp>.csv.
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

[[ $# -ge 1 ]] || die "usage: $0 <example> [arguments...]"

example="$1"
shift

case "$example" in
custom_dialect | read_records | sort_file | text_buffer_basics) ;;
*) die "unknown example '$example'" ;;
esac

preset="${PRESET:-debug}"
build_preset "$preset" >/dev/null
program="$(build_dir "$preset")/bin/$example"

if [[ "$example" == sort_file && $# -eq 2 ]]; then
    output="$(sorted_output_path "$example" "$1" "$2")"
    mkdir -p "$(dirname "$output")"
    set -- "$1" "$2" "$output"
fi

exec "$program" "$@"
