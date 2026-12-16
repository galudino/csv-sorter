# `scripts/`: build, run, and maintenance scripts

Everything the VS Code tasks do is a script here, so a terminal works just as
well. Run them from anywhere; they find the repository root themselves. They
need bash (3.2, as macOS ships, or later), CMake, and Ninja.

| Script | Does |
|--------|------|
| [`build.sh`](build.sh) | Configure and build a preset: `build.sh [debug\|release\|asan-ubsan]`; `--clean` first removes its build directory |
| [`test.sh`](test.sh) | Build a preset and run `ctest`: `test.sh [preset] [ctest args...]` |
| [`sort.sh`](sort.sh) | Run `simpleCSVsorter -c <column> < <file>` and save the output in `data/sorted/simpleCSVsorter/`; `--stdout` prints it instead, `--preset` picks the build |
| [`example.sh`](example.sh) | Build and run one of the [`examples/`](../examples/); `sort_file`'s output goes to `data/sorted/sort_file/` |
| [`benchmark.sh`](benchmark.sh) | Time the release build on every data set in `data/benchmark/`, best of 3 (`-r` to change) |
| [`fetch_data.sh`](fetch_data.sh) | Download the large benchmark CSVs, or copy them from a folder with `--from`; checks them against `SHA256SUMS` |
| [`format.sh`](format.sh) | clang-format every C file; `--check` changes nothing and fails if any file needs it |
| [`tidy.sh`](tidy.sh) | clang-tidy every C source; prefers clang-tidy 18, the version CI runs (`brew install llvm@18` on macOS, where Xcode has none), and warns when it has to use another |
| [`docs.sh`](docs.sh) | Build the Doxygen HTML; `--open` opens it, `--serve` serves it on port 8000 |
| [`common.sh`](common.sh) | Shared functions the others source: presets, output paths, timestamps |

```bash
scripts/test.sh                                         # build debug, run every test
scripts/test.sh asan-ubsan                              # the same with sanitizers
scripts/sort.sh data/sanity/noble_gases.csv atomic_mass # sort, and keep the output
scripts/sort.sh -s data/food.csv calories               # sort to the terminal
scripts/sort.sh -p release data/benchmark/2m-Sales-Records.csv Country
scripts/benchmark.sh
```

## Output names

`sort.sh` and `example.sh sort_file` write

```
data/sorted/<program>/<file>__<column>__<YYYY-MM-DD__HH-MM-SS.sss>.csv
```

for example
`data/sorted/simpleCSVsorter/movie_metadata__movie_title__2026-12-15__19-25-00.000.csv`.
The program, the input, the column, and the time to the millisecond are all
in the path, so no run overwrites another. Characters other than letters,
digits, `.`, `_`, and `-` in a column name become `-` (`Total Profit` becomes
`Total-Profit`). The time has no colons, which Windows doesn't allow in file
names. `data/sorted/` is ignored by git.
