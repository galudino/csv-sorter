# Building and developing {#developing}

[TOC]

## Requirements

CMake 3.25+, Ninja, and a C17 compiler (GCC or Clang); the tests are C17
too, and nothing is downloaded. Doxygen and Graphviz build this reference.
The scripts in `scripts/` need bash. The dev container in `.devcontainer/`
has all of them.

## Presets

```bash
scripts/test.sh [preset]
# or: cmake --preset debug && cmake --build --preset debug && ctest --preset debug
```

| Preset | Build |
|--------|-------|
| `debug` | `-O0 -g` |
| `release` | `-O3` |
| `asan-ubsan` | Debug with AddressSanitizer and UndefinedBehaviorSanitizer; any report fails the test |

Each builds into `build/<preset>`, with executables in `build/<preset>/bin`.
To fail on warnings, as CI does, add `-DCMAKE_COMPILE_WARNING_AS_ERROR=ON`
when configuring.

## Options

| Option | Default | Does |
|--------|---------|------|
| `CSV_SORTER_BUILD_TESTS` | on at top level | Unit tests, app tests, and example tests |
| `CSV_SORTER_BUILD_EXAMPLES` | on at top level | The programs in `examples/` |
| `CSV_SORTER_BUILD_DOCS` | on at top level | A `docs` target, if Doxygen is found |

## Tests

`ctest` runs three kinds:

- **Unit tests** (`tests/`, on the small harness in `test_harness.h`): the
  tokenizer at chunk sizes from 1 byte to 64 KiB; the table's key detection,
  ordering, stability, and errors; and randomized comparisons with a plainly
  stable reference sort.
- **App tests**: `simpleCSVsorter` on `data/food.csv` and the edge cases in
  `data/sanity/`, compared with `data/expected/`; real data sets, checked for
  order; and its failures on bad arguments and bad input.
- **Example tests**: each program in `examples/`, checked against its
  expected output.

## Documentation

```bash
scripts/docs.sh [--open | --serve]
```

writes this reference to `build/debug/docs/html/index.html`, and opens or
serves it.

## Style

`.clang-format` (LLVM-based, 4 spaces, 100 columns) formats every file;
`.clang-tidy` checks them. In VS Code, files format on save. From the
command line:

```bash
scripts/format.sh [--check]
scripts/tidy.sh
```

Every declaration has a Doxygen comment in the `///` style, with `\brief`,
`\param`, and `\return`; Doxygen warns about any that are missing.

## Test data

`data/food.csv` is the assignment's example; `data/sanity/` holds small
edge cases (an empty file, a file with no delimiters, short rows); and
`data/benchmark/` holds real data sets from 100 to 2 million records. The
large ones aren't in git:

```bash
scripts/fetch_data.sh          # download them
scripts/benchmark.sh           # time the release build on each
scripts/sort.sh <file> <column>  # sort one into data/sorted/
```
