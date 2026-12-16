#!/usr/bin/env bash
#
# Time simpleCSVsorter (release build) on the benchmark CSVs.
#
#   scripts/benchmark.sh [-r runs] [file.csv:column ...]
#
# With no files, times every data set in data/benchmark/ that is present
# (scripts/fetch_data.sh gets the large ones). Each file is sorted `runs`
# times (default 3) and the fastest wall-clock time is reported. Output is
# discarded, so the times measure reading, sorting, and writing, not the disk.
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

runs=3
if [[ "${1:-}" == "-r" ]]; then
    [[ $# -ge 2 ]] || die "-r needs a number"
    runs="$2"
    shift 2
fi

readonly benchmark_dir="$REPO_ROOT/data/benchmark"

if [[ $# -eq 0 ]]; then
    for rows in 100 1000 5000 10000 50000 100000 500000 1000000; do
        set -- "$@" "$benchmark_dir/$rows-Sales-Records.csv:Country"
    done
    set -- "$@" \
        "$benchmark_dir/2m-Sales-Records.csv:Country" \
        "$benchmark_dir/movie_metadata.csv:movie_title" \
        "$benchmark_dir/us-covid19-deaths-over-time.csv:tot_death"
fi

build_preset release >/dev/null
program="$(build_dir release)/bin/simpleCSVsorter"

printf '%-34s %-14s %10s %12s %10s\n' "File" "Column" "Size (MB)" "Records" "Best (s)"

TIMEFORMAT="%3R"
for spec in "$@"; do
    file="${spec%:*}"
    column="${spec##*:}"

    if [[ ! -f "$file" ]]; then
        note "skipping $(relative_path "$file") (not present; see scripts/fetch_data.sh)"
        continue
    fi

    bytes="$(wc -c <"$file" | tr -d ' ')"
    lines="$(wc -l <"$file" | tr -d ' ')"
    # wc counts line breaks, so a last line without one isn't counted.
    if [[ -n "$(tail -c 1 "$file")" ]]; then
        lines=$((lines + 1))
    fi
    best=""

    for ((run = 0; run < runs; ++run)); do
        seconds="$({ time "$program" -c "$column" <"$file" >/dev/null; } 2>&1 | tail -n 1)"
        if [[ -z "$best" ]] || awk -v a="$seconds" -v b="$best" 'BEGIN { exit !(a < b) }'; then
            best="$seconds"
        fi
    done

    # Records, not lines: the header doesn't count. (Quoted line breaks
    # would make this approximate; these data sets have none.)
    printf '%-34s %-14s %10.1f %12d %10s\n' "$(basename "$file")" "$column" \
        "$(awk -v b="$bytes" 'BEGIN { print b / 1000000 }')" "$((lines > 0 ? lines - 1 : 0))" "$best"
done
