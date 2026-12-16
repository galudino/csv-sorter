#!/usr/bin/env bash
#
# Get the large benchmark CSVs, which are too big for git, into data/benchmark/.
#
#   scripts/fetch_data.sh                 # download the sales records
#   scripts/fetch_data.sh --from <dir>    # copy every data set found in <dir>
#
# Downloads come from E for Excel's free sample data
# (https://excelbianalytics.com/wp/downloads-18-sample-csv-files-data-sets-for-testing-sales/):
# 50000, 100000, 500000, 1000000 and 2m Sales Records. Needs curl and unzip.
#
# --from copies any of the data sets in data/benchmark/SHA256SUMS that the
# directory has, including movie_metadata.csv (the IMDB 5000 data set from the
# course), which has no download here because it isn't ours to redistribute.
#
# Each file is checked against data/benchmark/SHA256SUMS. A mismatch is
# reported, not fatal: a source may have republished its data.
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

readonly benchmark_dir="$REPO_ROOT/data/benchmark"
readonly sums="$benchmark_dir/SHA256SUMS"
readonly sales_base="https://excelbianalytics.com/wp/wp-content/uploads"

# Print a file's SHA-256.
sha256() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | cut -d ' ' -f 1
    else
        shasum -a 256 "$1" | cut -d ' ' -f 1
    fi
}

# Compare a file in data/benchmark/ with its line in SHA256SUMS.
verify() {
    local name="$1" expected actual
    expected="$(awk -v name="$name" '$2 == name { print $1 }' "$sums")"
    actual="$(sha256 "$benchmark_dir/$name")"

    if [[ -z "$expected" ]]; then
        note "$name: no checksum on record"
    elif [[ "$actual" == "$expected" ]]; then
        echo "  $name: checksum OK"
    else
        note "$name: checksum differs from SHA256SUMS (the source may have changed)"
    fi
}

# Where each sales-records archive is, by row count.
sales_url() {
    case "$1" in
    50000 | 100000 | 500000) printf '%s/2017/07/%s-Sales-Records.zip' "$sales_base" "$1" ;;
    1000000) printf '%s/2017/07/1000000%%20Sales%%20Records.zip' "$sales_base" ;;
    2m) printf '%s/2020/09/2m-Sales-Records.zip' "$sales_base" ;;
    *) die "no download for $1" ;;
    esac
}

download_sales() {
    command -v curl >/dev/null 2>&1 || die "curl not found"
    command -v unzip >/dev/null 2>&1 || die "unzip not found"

    local rows name

    # Global, so the EXIT trap can still see it after this function returns.
    scratch="$(mktemp -d)"
    trap 'rm -rf "$scratch"' EXIT

    for rows in 50000 100000 500000 1000000 2m; do
        name="$rows-Sales-Records.csv"
        if [[ -f "$benchmark_dir/$name" ]]; then
            echo "  $name: already present"
            continue
        fi

        echo "Downloading $name"
        curl --fail --location --silent --show-error --output "$scratch/$rows.zip" "$(sales_url "$rows")"

        # Each archive holds one CSV; skip macOS resource forks if any.
        unzip -p "$scratch/$rows.zip" '*.csv' -x '__MACOSX/*' >"$scratch/$name"
        mv "$scratch/$name" "$benchmark_dir/$name"
        rm -f "$scratch/$rows.zip"
        verify "$name"
    done
}

copy_from() {
    local source_dir="$1" name copied=0
    [[ -d "$source_dir" ]] || die "no such directory: $source_dir"

    while read -r _ name; do
        if [[ -f "$benchmark_dir/$name" ]]; then
            echo "  $name: already present"
        elif [[ -f "$source_dir/$name" ]]; then
            cp "$source_dir/$name" "$benchmark_dir/$name"
            chmod 644 "$benchmark_dir/$name"
            echo "Copied $name"
            verify "$name"
            copied=$((copied + 1))
        fi
    done <"$sums"

    echo "Copied $copied files from $source_dir"
}

mkdir -p "$benchmark_dir"

case "${1:-}" in
--from)
    [[ $# -eq 2 ]] || die "usage: $0 --from <dir>"
    copy_from "$2"
    ;;
"") download_sales ;;
*) die "unknown option '$1' (see the comment at the top of $0)" ;;
esac
