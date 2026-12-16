#!/usr/bin/env bash
#
# Format every C source and header with clang-format (.clang-format).
#
#   scripts/format.sh           # rewrite files in place
#   scripts/format.sh --check   # change nothing; fail if any file needs formatting
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

cd "$REPO_ROOT"

clang_format="${CLANG_FORMAT:-clang-format}"
command -v "$clang_format" >/dev/null 2>&1 || die "clang-format not found (set CLANG_FORMAT)"

if [[ "${1:-}" == "--check" ]]; then
    git ls-files -z --cached --others --exclude-standard '*.c' '*.h' | xargs -0 "$clang_format" --dry-run --Werror
    echo "Formatting is clean."
else
    git ls-files -z --cached --others --exclude-standard '*.c' '*.h' | xargs -0 "$clang_format" -i
    echo "Formatted $(git ls-files --cached --others --exclude-standard '*.c' '*.h' | wc -l | tr -d ' ') files."
fi
