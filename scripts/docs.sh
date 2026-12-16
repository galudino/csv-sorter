#!/usr/bin/env bash
#
# Build the Doxygen documentation, and optionally serve it.
#
#   scripts/docs.sh            # build/debug/docs/html/index.html
#   scripts/docs.sh --serve    # then serve it on http://localhost:8000
#   scripts/docs.sh --open     # then open it in a browser
#
# Needs doxygen and graphviz (dot).
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

cd "$REPO_ROOT"

command -v doxygen >/dev/null 2>&1 || die "doxygen not found"

cmake --preset debug >/dev/null
cmake --build --preset debug --target docs

html="$(build_dir debug)/docs/html"
echo "Docs: $(relative_path "$html")/index.html"

case "${1:-}" in
--serve)
    command -v python3 >/dev/null 2>&1 || die "python3 not found"
    exec python3 -m http.server 8000 --directory "$html"
    ;;
--open)
    if command -v open >/dev/null 2>&1; then
        open "$html/index.html"         # macOS
    elif command -v xdg-open >/dev/null 2>&1; then
        xdg-open "$html/index.html"     # Linux
    else
        note "open $html/index.html in a browser"
    fi
    ;;
"") ;;
*) die "unknown option '$1'" ;;
esac
