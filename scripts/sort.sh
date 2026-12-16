#!/usr/bin/env bash
#
# Sort a CSV with simpleCSVsorter, as the assignment runs it
# (simpleCSVsorter -c <column> < file.csv), and keep the output.
#
#   scripts/sort.sh [options] <file.csv> <column>
#
# Options:
#   -p, --preset <name>   Build to run: debug (default), release, asan-ubsan.
#   -s, --stdout          Print the sorted CSV instead of saving it.
#
# The output goes to
#
#   data/sorted/simpleCSVsorter/<file>__<column>__<YYYY-MM-DD__HH-MM-SS.sss>.csv
#
# so runs never overwrite each other. data/sorted/ is ignored by git.
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

readonly executable=simpleCSVsorter

usage() {
    sed -n '3,16s/^# \{0,1\}//p' "$0" >&2
    exit 2
}

preset=debug
to_stdout=false

while [[ $# -gt 0 ]]; do
    case "$1" in
    -p | --preset)
        [[ $# -ge 2 ]] || usage
        preset="$2"
        shift 2
        ;;
    -s | --stdout)
        to_stdout=true
        shift
        ;;
    -h | --help) usage ;;
    -*) die "unknown option '$1'" ;;
    *) break ;;
    esac
done

[[ $# -eq 2 ]] || usage
input="$1"
column="$2"

[[ -f "$input" ]] || die "no such file: $input"

build_preset "$preset" >/dev/null
program="$(build_dir "$preset")/bin/$executable"

if $to_stdout; then
    exec "$program" -c "$column" <"$input"
fi

output="$(sorted_output_path "$executable" "$input" "$column")"
mkdir -p "$(dirname "$output")"

# Bash's time keyword reports wall-clock seconds to stderr.
TIMEFORMAT="%3R"
status=0
{ time "$program" -c "$column" <"$input" >"$output"; } 2>"$output.time" || status=$?

# The last line is the time; anything before it is the sorter's own stderr.
sed '$d' "$output.time" >&2
seconds="$(tail -n 1 "$output.time")"
rm -f "$output.time"

if [[ $status -ne 0 ]]; then
    # Don't leave an empty or partial file behind.
    rm -f "$output"
    exit "$status"
fi

echo "Sorted $(relative_path "$input") by '$column' in ${seconds}s ($preset): $(relative_path "$output")"
