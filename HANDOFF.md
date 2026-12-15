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
| Unit and app tests (doctest, ctest) | 47 tests, all passing |
| Presets `debug`, `release`, `asan-ubsan` with GCC | Pass, warnings as errors |
| Clang 18 plain debug build | Passes |
| Clang 18 with ASan/UBSan | **Not run**: the cloud container had no `libclang-rt` |
| clang-format, clang-tidy | Clean |
| Doxygen (1.9.8) | Zero warnings |
| End-to-end check | 50,000 generated IMDB-like rows matched a Python `csv`-module reference byte for byte on all 28 columns |
| GitHub Actions (CI, Docs) | **Never observed**: first runs started on the push |
| `.vscode/` tasks, launch, settings | **Never opened in VS Code** |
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
2. **Run the Clang sanitizer build locally:** configure `asan-ubsan` with
   `CC=clang CXX=clang++` and run `ctest`.
3. **Open the folder in VS Code and try everything in `.vscode/`.**
   - `launch.json` uses `cppdbg` with `"MIMode": "gdb"` and
     `"miDebuggerPath": "/usr/bin/gdb"`. **On macOS that fails**: add `osx`
     overrides (`"MIMode": "lldb"`, no `miDebuggerPath`), or switch to the
     CodeLLDB extension. The configurations rely on stdin redirection
     (`< file` in `args`); check it works with lldb.
   - Run each task once: build, test, ASan, Run: Sort a CSV (both), every
     Run: Example, Data: Generate Movies CSV, Docs: Build, Docs: Serve, and the
     three Clang tasks. Tasks use `python3`, `clang-format` and
     `run-clang-tidy`; on macOS with Homebrew LLVM these may not be on `PATH`.
   - Check that clang-format runs on save and that typing `///` above a
     function gives a block in the repository's style.
4. **Build the dev container** (Dev Containers: Reopen in Container) or create
   a Codespace. `postCreateCommand` configures and builds `debug`; check that,
   the extensions, and that port 8000 forwards for Docs: Serve.
5. **Fix the platform-specific line in `README.md`:** the Documentation
   section says `open build/debug/docs/html/index.html`, which is macOS only.
   Mention `xdg-open` too, or just say to open the file.
6. **Optional: GitHub Pages for the docs.** The repo is private, so Pages needs
   a paid plan. If available: Settings → Pages → Source: GitHub Actions, then
   add the repository variable `PUBLISH_DOCS=true`.
7. **Optional: benchmark on real hardware.** The timings in `README.md` and
   `docs/sorting.md` were taken in a cloud container on 400,000 generated rows
   (95 MB, `-O3`). Re-run them on a real machine, and on the real IMDB
   `movie_metadata.csv` if the owner has it (don't commit it), and update both
   files if the numbers change much.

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
tests/               doctest (C++20) unit tests + app tests on data/
docs/                Doxyfile.in, main page and guides (Doxygen input)
scripts/             generate_movies.py (IMDB-shaped CSVs)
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
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan && ctest --preset asan-ubsan
cmake --build --preset debug --target docs          # needs doxygen + graphviz
clang-format --dry-run --Werror $(git ls-files '*.c' '*.h' '*.cpp' '*.hpp')
run-clang-tidy -quiet -p build/debug "$PWD/(components|app|examples)/"
scripts/generate_movies.py 100000 > data/generated/movies-100000.csv
```

The first configure fetches doctest v2.5.3, so it needs network access.

## Conventions to keep

The owner wants code in **their current style**, taken from their 2026 repos
(mainly `galudino/graph-matching`, which has a C side; also `cpp-starter`,
`sentinel-firmware`, `sentinel-client`). **Don't** model anything on their
older (2018–2021) projects.

- C17 (`-std=c17`, `_POSIX_C_SOURCE=200809L` per target); tests in C++20.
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
