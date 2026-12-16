#!/usr/bin/env bash
#
# Run clang-tidy (.clang-tidy) on every C source, using the debug preset's
# compile_commands.json.
#
#   scripts/tidy.sh
#
# Uses CLANG_TIDY if set, else clang-tidy on PATH, else Homebrew's LLVM
# (Xcode doesn't ship clang-tidy). Fails if clang-tidy reports anything.
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

cd "$REPO_ROOT"

find_clang_tidy() {
    local candidate
    for candidate in "${CLANG_TIDY:-}" clang-tidy clang-tidy-18 \
        /opt/homebrew/opt/llvm/bin/clang-tidy /usr/local/opt/llvm/bin/clang-tidy; do
        if [[ -n "$candidate" ]] && command -v "$candidate" >/dev/null 2>&1; then
            command -v "$candidate"
            return
        fi
    done
    die "clang-tidy not found (brew install llvm, or apt install clang-tidy, or set CLANG_TIDY)"
}

clang_tidy="$(find_clang_tidy)"

# Configure only: clang-tidy needs the compile commands, not the build.
cmake --preset debug >/dev/null

jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
log="$(mktemp)"
trap 'rm -f "$log"' EXIT

git ls-files -z --cached --others --exclude-standard 'app/*.c' 'components/*.c' 'examples/*.c' 'tests/*.c' |
    xargs -0 -n 1 -P "$jobs" "$clang_tidy" -p build/debug --quiet >"$log" 2>/dev/null || true

if grep -qE '(warning|error):' "$log"; then
    cat "$log"
    die "clang-tidy found problems"
fi
echo "clang-tidy is clean ($clang_tidy)."
