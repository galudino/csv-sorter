# Building and developing {#developing}

[TOC]

## Requirements

CMake 3.25+, Ninja, and a C17 compiler (GCC or Clang). The tests are C++20
and fetch [doctest](https://github.com/doctest/doctest) when configured.
Doxygen and Graphviz build this reference. The dev container in
`.devcontainer/` has all of them.

## Presets

```bash
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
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

- **Unit tests** (doctest, `tests/`): the tokenizer at chunk sizes from 1
  byte to 64 KiB; the table's key detection, ordering, stability, and
  errors; and randomized comparisons with `std::ranges::stable_sort`.
- **App tests**: `simpleCSVsorter` on `data/food.csv`, compared with the
  expected files, and its failures on bad arguments.
- **Example tests**: each program in `examples/`, checked against its
  expected output.

## Documentation

```bash
cmake --build --preset debug --target docs
```

writes this reference to `build/debug/docs/html/index.html`.

## Style

`.clang-format` (LLVM-based, 4 spaces, 100 columns) formats every file;
`.clang-tidy` checks them. In VS Code, files format on save. From the
command line:

```bash
git ls-files '*.c' '*.h' '*.cpp' '*.hpp' | xargs clang-format -i
run-clang-tidy -quiet -p build/debug '^.*/(app|components|examples|tests)/.*\.(c|cpp)$'
```

Every declaration has a Doxygen comment in the `///` style, with `\brief`,
`\param`, and `\return`; Doxygen warns about any that are missing.

## Test data

`data/food.csv` is the assignment's example. `data/movies.csv` has 100 rows
shaped like the IMDB data the assignments use, from
`scripts/generate_movies.py`, which can write as many as you need:

```bash
scripts/generate_movies.py 100000 > /tmp/movies.csv
```
