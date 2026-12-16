#!/usr/bin/env bash
#
# Run clang-tidy (.clang-tidy) on every C source, using the debug preset's
# compile_commands.json.
#
#   scripts/tidy.sh
#
# Prefers clang-tidy 18, the version CI runs, since checks change between
# versions: newer ones miss some things 18 flags. It looks for, in order:
# CLANG_TIDY if set; clang-tidy-18 (apt); Homebrew's llvm@18
# (brew install llvm@18); then any other clang-tidy, with a warning that
# CI may disagree. Xcode doesn't ship clang-tidy. Fails if clang-tidy
# reports anything.
#

# shellcheck source=common.sh
source "$(dirname "$0")/common.sh"

cd "$REPO_ROOT"

# The version CI's lint job uses (.github/workflows/ci.yml).
readonly ci_major_version=18

find_clang_tidy() {
    local candidate
    for candidate in "${CLANG_TIDY:-}" \
        "clang-tidy-$ci_major_version" \
        "/opt/homebrew/opt/llvm@$ci_major_version/bin/clang-tidy" \
        "/usr/local/opt/llvm@$ci_major_version/bin/clang-tidy" \
        clang-tidy \
        /opt/homebrew/opt/llvm/bin/clang-tidy \
        /usr/local/opt/llvm/bin/clang-tidy; do
        if [[ -n "$candidate" ]] && command -v "$candidate" >/dev/null 2>&1; then
            command -v "$candidate"
            return
        fi
    done
    die "clang-tidy not found (brew install llvm@$ci_major_version, apt install clang-tidy-$ci_major_version, or set CLANG_TIDY)"
}

clang_tidy="$(find_clang_tidy)"

# "LLVM version 19.1.7" or "Ubuntu LLVM version 18.1.3" -> 19 or 18.
major_version="$("$clang_tidy" --version | sed -n 's/.*LLVM version \([0-9][0-9]*\).*/\1/p' | head -n 1)"
if [[ "$major_version" != "$ci_major_version" ]]; then
    note "using clang-tidy ${major_version:-of unknown version}; CI uses $ci_major_version and may report" \
        "things this doesn't (brew install llvm@$ci_major_version, or apt install clang-tidy-$ci_major_version)"
fi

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
echo "clang-tidy ${major_version:-?} is clean ($clang_tidy)."
