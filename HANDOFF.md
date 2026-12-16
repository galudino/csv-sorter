# Handoff: csv-sorter

Notes for the next session working on this repository. Read this, then the
root [`README.md`](README.md), before changing anything. Delete this file once
its open items are done.

## What this is

A 2026 redo of Rutgers 01:198:214 (Systems Programming) Project 0, *Simple CSV
Sorter*, from Fall 2018:

```bash
cat movie_metadata.csv | ./build/release/bin/simpleCSVsorter -c movie_title > sorted.csv
```

It reads a CSV from standard input, sorts the records by the named column with
the project's own mergesort, and writes the header and sorted records to
standard output. Projects 1 (multiprocess, `fork()` over a directory tree) and
2 (multithreaded) build on it, so the work is in reusable components and
`app/main.c` stays thin.

The assignment PDFs (Asst0, Asst1, Asst2) are **not** in the repository and
must not be added: their footer says not to distribute them. Ask the owner for
them if you need the exact rules.

## State at handoff

`main` on GitHub has three commits: GitHub's initial commit (`LICENSE`, C
`.gitignore`), the sorter, and the docs/examples/editor setup. The working tree
was clean.

| Area | Status |
|------|--------|
| Tokenizer, table, mergesort, app | Done |
| Unit and app tests (C17 harness, ctest) | 37 unit test cases in 2 executables, 15 app tests, 4 example tests; all passing |
| Presets `debug`, `release`, `asan-ubsan` with GCC | Pass, warnings as errors (cloud session) |
| Presets `debug`, `release`, `asan-ubsan` with Apple Clang 21 | Pass, warnings as errors (local, macOS) |
| clang-format, clang-tidy | Clean |
| Doxygen (1.9.8) | Zero warnings |
| End-to-end check | 50,000 generated IMDB-like rows matched a Python `csv`-module reference byte for byte on all 28 columns |
| Benchmarks on real data | `scripts/benchmark.sh` on an M1 Max; numbers in `README.md` |
| GitHub Actions (CI, Docs) | **Never observed**: first runs started on the push |
| `.vscode/` tasks, launch, settings | Reworked for clangd and CodeLLDB; every task is a script in `scripts/`, and the scripts were run from a terminal. The tasks and launch configurations themselves haven't been run from VS Code |
| `.devcontainer/` | **Never built**: no Docker in the cloud container |

## Open items, best done on a real machine

These came out of the cloud session because it had no editor, no Docker, no
working `gh` login, and an incomplete Clang install. Do them in roughly this
order; the owner may add more.

1. **Check the first GitHub Actions runs.** `gh run list`, then `gh run view
   --log-failed` for any failure.
   - `ci.yml` installs `g++-14`, `clang-18` and `libclang-rt-18-dev` on
     `ubuntu-24.04`; check the apt step succeeds.
   - `docs.yml` fails on *any* Doxygen warning (it greps `doxygen.log`). Its
     build job also runs on `ubuntu-24.04`, whose apt Doxygen is 1.9.8, the
     version that was warning-free, so failures there mean a real problem;
     fix the sources rather than loosening the check.
   - The Clang ASan/UBSan matrix entry has never run anywhere. If it fails,
     that's new information, not a regression.
2. ~~Run the Clang sanitizer build locally.~~ Done with Apple Clang 21.
3. **Open the folder in VS Code and try everything in `.vscode/`.**
   - `launch.json` now uses CodeLLDB (`"type": "lldb"`, with `"stdio"` for
     the input file). Check each configuration starts and stops at a
     breakpoint.
   - Run each task once from VS Code. The scripts behind them all ran from a
     terminal; what's untested is the `${command:cmake.activeConfigurePresetName}`
     plumbing.
   - Check that clangd shows no squigglies once `build/debug` is configured,
     that clang-format runs on save, and that typing `///` above a function
     gives a block in the repository's style.
4. **Build the dev container** (Dev Containers: Reopen in Container) or create
   a Codespace. `postCreateCommand` configures and builds `debug`; check that,
   the extensions, and that port 8000 forwards for Docs: Serve.
5. ~~Fix the platform-specific `open` in `README.md`.~~ Done: `scripts/docs.sh --open`
   uses `open` or `xdg-open`.
6. **Optional: GitHub Pages for the docs.** The repo is private, so Pages needs
   a paid plan. If available: Settings → Pages → Source: GitHub Actions, then
   add the repository variable `PUBLISH_DOCS=true`.
7. ~~Benchmark on real hardware.~~ Done: end-to-end times on real data are
   in `README.md`. The sort-only comparison table (inlined vs. function
   pointer vs. `qsort`) is still from the cloud container.
8. **Try `scripts/fetch_data.sh` without `--from`.** Its URLs answer (checked
   with header-only requests), but nothing was downloaded, so whether the
   downloads match `SHA256SUMS` is unknown. A mismatch is reported, not fatal.

Building needs POSIX (`read(2)`, `sh`, `cmp`): Linux and macOS work, and on
Windows use WSL or the dev container.

## Design decisions the owner may revisit

All are documented in `README.md` under Assumptions and in `docs/`:

- **`\` is the escape character by default** (the owner asked for this), so
  `C:\dir` loses its backslashes. A dialect with escape `'\0'` turns escaping off.
- **Numeric vs. text is detected per column**: numeric only if *every*
  non-empty key parses as a decimal number (no `inf`, `nan` or hex).
- **Keys are trimmed** of ASCII whitespace and U+00A0, which the IMDB data
  leaves after every title. Records are written exactly as read, except CRLF
  becomes LF.
- **Empty keys sort first**, in input order; the sort is stable.
- **File layout differs from the assignment's** (`simpleCSVsorter.c/.h` became
  components plus `app/main.c`); the executable is still `simpleCSVsorter` and
  `mergesort.c` still exists.

## How the code is built

```
components/support/  status_code, text_buffer (growable byte array)
components/csv/      csv_reader: chunked read(2) + FSM tokenizer
components/table/    csv_table (rows, keys, load/sort/write), mergesort.c
app/                 main.c -> simpleCSVsorter
examples/            four programs, checked by ctest, quoted in the docs
tests/               C17 unit tests on a small harness + app tests on data/
docs/                Doxyfile.in, main page and guides (Doxygen input)
data/                food.csv, sanity/ edge cases, benchmark/ real data, expected/
scripts/             bash: build, test, sort, benchmark, fetch data, lint, docs
```

- **Tokenizer:** reads 64 KiB chunks; states FIELD_START, FIELD, FIELD_ESCAPE,
  ENCLOSURE, ENCLOSURE_ESCAPE, ENCLOSURE_END, kept in the reader so any field
  can cross a chunk boundary. Tests run every case at chunk sizes 1, 2, 3, 7
  and 64 KiB.
- **Table:** one text arena holds each record's raw text followed by its
  trimmed key. Each `csv_row` is 32 bytes and carries the key itself: a
  `double`, or the first 8 key bytes packed big-endian, so most comparisons
  never touch the text.
- **Sort:** bottom-up mergesort with insertion-sorted runs of 32 and one
  scratch array; the comparison `row_before()` is `static inline`. That
  inlining saved 15–25% over a function pointer; the 8-byte key prefix saved
  more (up to 3x on short keys). Load/tokenize (~500 ms on 95 MB) now costs
  more than the sort.

## Commands

```bash
scripts/test.sh [debug|release|asan-ubsan]
scripts/sort.sh <file.csv> <column>      # output in data/sorted/simpleCSVsorter/
scripts/benchmark.sh
scripts/fetch_data.sh [--from <dir>]
scripts/docs.sh [--open|--serve]         # needs doxygen + graphviz
scripts/format.sh --check
scripts/tidy.sh
```

## Conventions to keep

The owner wants code in **their current style**, taken from their 2026 repos
(mainly `galudino/graph-matching`, which has a C side; also `cpp-starter`,
`sentinel-firmware`, `sentinel-client`). **Don't** model anything on their
older (2018–2021) projects.

- C17 everywhere (`-std=c17`, `_POSIX_C_SOURCE=200809L` per target),
  tests included: the project is `LANGUAGES C` only. A C++ variant is
  planned as a separate project; the headers keep their `extern "C"` guards
  for it.
- Sorted output goes to `data/sorted/<program>/<file>__<column>__<YYYY-MM-DD__HH-MM-SS.sss>.csv`
  (`scripts/common.sh`), never next to the input.
- VS Code tasks call scripts in `scripts/`; keep them usable without VS Code.
  Task labels: `Run App: ...`, `Run Example: ...`.
- Typedef'd structs with `self` first; `init`/`deinit` pairs; fallible
  functions return `status_code`, and library code never prints or exits.
- `///` Doxygen blocks with `\file`, `\brief`, `\details`, `\param`, `\return`,
  `\author Gemuele (Gem) Aludino`, `\date`; each header in a `\defgroup` from
  `docs/groups.dox` via `\addtogroup`.
- Components under `components/<name>/{include/csv_sorter,src}`, CMake alias
  targets `csv_sorter::<name>`, and `csv_sorter_set_warnings()` on every target.
- `.clang-format`: LLVM-based, 4-space indent, 100 columns, `InsertBraces`.
- Every directory has a `README.md` for GitHub browsing (sentinel-firmware
  style: a title, a table of files, "See also"). Keep them current. Never add
  `.github/README.md`: it would replace the root README on GitHub.
- In docs, avoid `\r`, `\t` and `"` inside Doxygen code spans: they cause
  warnings, and the docs workflow fails on warnings.
- Commits are authored as the owner; don't add model names to commits, code
  or docs. Ask before pushing.

## Reference

- Docs as built at handoff (private Claude artifact, owner only):
  https://claude.ai/artifact/FhZPs4qMeTWoeEXcGc1xy8
- Previous cloud session: https://claude.ai/code/session_01SZMsNu8o6c8JV8SDZEYmKZ
