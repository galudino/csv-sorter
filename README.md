# csv-sorter

Sorts a CSV from standard input by one column and writes it to standard
output: a redo of Rutgers 01:198:214 (Systems Programming) Project 0,
*Simple CSV Sorter*, from Fall 2018. In C17, with POSIX `read(2)`. Each module
is a set of typedef'd structs with functions that take the instance first
(`csv_reader *self`, or `const csv_reader *self` when they don't change it).

Projects 1 and 2 (a multiprocess and a multithreaded sorter over directory
trees) build on this one, so the tokenizer and the table are components of
their own, and the application is a thin `main.c` over them.

| Where | What |
|-------|------|
| [`app/`](app/) | `simpleCSVsorter` itself |
| [`components/`](components/) | The libraries: [`support`](components/support/), [`csv`](components/csv/) (the tokenizer), [`table`](components/table/) (keys and the sort) |
| [`examples/`](examples/) | Small programs that use each component; built and checked by `ctest` |
| [`tests/`](tests/) | Unit tests (C17, with a small harness of their own) and app tests |
| [`docs/`](docs/) | The Doxygen reference: main page, guides, diagrams |
| [`data/`](data/) | Edge-case inputs, real data sets for benchmarks, and expected outputs |
| [`scripts/`](scripts/) | Build, test, sort, benchmark, fetch data, lint, docs: what the VS Code tasks run, usable from any terminal |
| [`.vscode/`](.vscode/) · [`.devcontainer/`](.devcontainer/) | VS Code tasks, debugging, formatting; Codespaces |
| [`.github/workflows/`](.github/workflows/) | CI and the docs build |

## Building

Needs CMake 3.25+, Ninja, and a C17 compiler (GCC or Clang). Everything,
tests included, is C; nothing is downloaded. Linux and macOS work as they are;
on Windows, use WSL or the dev container, since the reader uses POSIX
`read(2)`.

```bash
scripts/test.sh            # configure, build, and test the debug preset
```

which runs

```bash
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
```

The `release` and `asan-ubsan` presets work the same way
(`scripts/test.sh asan-ubsan`). Executables land in `build/<preset>/bin`.
[`scripts/`](scripts/) has the rest: sorting a file, benchmarks, data, lint,
and docs.

## Documentation

The Doxygen reference has a main page, guides to usage, the tokenizer, the
sort, and development, the tokenizer's state diagram, call graphs, and the
example programs:

```bash
scripts/docs.sh --open    # needs doxygen and graphviz
```

builds it into `build/debug/docs/html/` and opens `index.html` in your
browser.

The [Docs workflow](.github/workflows/docs.yml) builds it on every push;
download `api-reference` from the run, or turn on GitHub Pages as its
[README](.github/workflows/README.md) describes.

## Developing in VS Code or Codespaces

Open the folder and install the recommended extensions (clangd, CodeLLDB,
CMake Tools), or create a Codespace, whose container has every tool installed
and builds on creation. clang-format runs on save; **Ctrl+Shift+B** builds;
the **Run Task** menu has tasks to test, sort a file, benchmark, run the
examples, fetch data, build and serve the docs, and lint, each a script in
[`scripts/`](scripts/); the Run and Debug view debugs the program with a file
on its standard input, the tests, and the examples. See
[`.vscode/`](.vscode/) and [`.devcontainer/`](.devcontainer/).

## Running

```bash
cat movie_metadata.csv | ./build/release/bin/simpleCSVsorter -c movie_title > sorted.csv
```

or, keeping each run's output under its own name in `data/sorted/`:

```bash
scripts/sort.sh -p release data/benchmark/movie_metadata.csv movie_title
# Sorted data/benchmark/movie_metadata.csv by 'movie_title' in 0.010s (release):
#   data/sorted/simpleCSVsorter/movie_metadata__movie_title__2026-12-15__19-25-00.000.csv
```

| Flag | Meaning |
|------|---------|
| `-c <column>` | Column to sort by, as the header names it. Required. |

The header stays first; the records follow in ascending order of the
column's fields.

- **Numbers or text.** A column whose non-empty fields are all decimal
  numbers sorts by value (`-10 < 9 < 200`). Any other column sorts byte by
  byte, as `strcmp` compares.
- **Empty fields first**, in their input order.
- **Stable.** Records with equal fields keep their input order.
- **Whitespace** at the ends of a field doesn't count when sorting, and
  neither does U+00A0 (no-break space), which the IMDB data set leaves after
  every title.
- **Records are written as they were read**: same quoting, same spacing.
  CRLF line breaks become LF.

On a bad input (no `-c`, no such column, a record with the wrong number of
fields, an enclosure that never closes), it prints the reason and the line
number to standard error, writes nothing to standard output, and exits
with status 1.

## Design

```
components/
  support/   status_code, text_buffer (growable byte array)
  csv/       csv_reader: record-at-a-time tokenizer over a file descriptor
  table/     csv_table: rows and their keys; mergesort.c
app/         main.c: simpleCSVsorter
tests/       unit tests, and tests that run the app on data/
```

### Tokenizer (`csv_reader`)

`csv_reader_next()` reads one record. It fills a fixed-size chunk with
`read(2)` (64 KiB by default) and runs each byte through a finite-state
machine. The state lives in the reader, not on the stack, so a field, an
enclosure, or an escape can be split across chunks at any byte, and reading
simply resumes in the next chunk. Memory is the chunk plus the longest
record, however big the file is.

| State | On delimiter | On line break | On `"` | On `\` | On other |
|-------|--------------|---------------|--------|--------|----------|
| `FIELD_START` | end field | end record (or skip a blank line) | → `ENCLOSURE` | → `FIELD_ESCAPE` | append → `FIELD` (skip spaces) |
| `FIELD` | end field → `FIELD_START` | end record | append | → `FIELD_ESCAPE` | append |
| `FIELD_ESCAPE` | append → `FIELD` | append → `FIELD` | append → `FIELD` | append → `FIELD` | append → `FIELD` |
| `ENCLOSURE` | append | append | → `ENCLOSURE_END` | → `ENCLOSURE_ESCAPE` | append |
| `ENCLOSURE_ESCAPE` | append → `ENCLOSURE` | append → `ENCLOSURE` | append → `ENCLOSURE` | append → `ENCLOSURE` | append → `ENCLOSURE` |
| `ENCLOSURE_END` | end field → `FIELD_START` | end record | append `"` → `ENCLOSURE` | → `FIELD_ESCAPE` | append → `FIELD` |

`ENCLOSURE_END` exists because a `"` inside an enclosure is ambiguous until
the next byte: `""` is a literal quote (RFC 4180), and anything else closed
the enclosure. The escape states exist for the same reason: an escape at the
end of a chunk needs to remember itself. Ending the input in `ENCLOSURE` or
`ENCLOSURE_ESCAPE` is an error; ending it anywhere else ends the record.

The delimiter, enclosure, and escape are a `csv_dialect`; `','`, `'"'`, and
`'\\'` by default. An escape of `'\0'` turns escaping off. Spaces and tabs
outside an enclosure are trimmed from the ends of a field, and carriage
returns outside one are dropped.

The reader keeps each record's raw text as well as its fields, copied a span
at a time rather than a byte at a time: from the start of the record to the
line break, or to the end of the chunk before the chunk is overwritten.

### Table (`csv_table`)

The whole input has to be in memory to sort it, so it goes in one growable
buffer: the header's raw text, then each record's raw text followed by its
sort key. A `csv_row` is 32 bytes and refers to that text by offset, since
the buffer moves as it grows. On a 95 MB input, peak memory is 120 MB.

Once every record is read, the column's kind is decided: numbers if every
non-empty key parses as a decimal number (`inf`, `nan`, and hex don't
count), text otherwise. Then each row's key goes *in the row*:

- **Numbers:** the parsed `double`, so `strtod` runs once per row, not
  once per comparison.
- **Text:** the key's first 8 bytes, big-endian and zero-padded, in a
  `uint64_t`. Integer order on that prefix is `strcmp` order, so most
  comparisons settle without touching the text at all. `strcmp` runs on the
  rest of the keys only when their prefixes tie.

### Sort (`mergesort.c`)

Bottom-up mergesort: insertion-sort runs of 32 rows, then merge pairs of runs
back and forth between the rows and one scratch array, doubling the run
length each pass. Mergesort because the assignment asks for it, and because
it's stable, which "empty fields first, in input order" needs (`qsort` makes
no such promise). Two shortcuts: a merge whose runs are already in order is a
`memcpy`, and the scratch array is allocated before anything moves, so a
failed allocation leaves the rows as they were.

`row_before()`, the comparison, is `static inline`, so it's compiled into the
sort's loops rather than called through a function pointer as `qsort`'s
comparator is. Sort times alone, on 400,000 rows (95 MB, generated to look
like the IMDB data, measured in a cloud container), best of 5, `-O3`:

| Sort | `movie_title` | `director_name` | `gross` (number) |
|------|--------------:|----------------:|-----------------:|
| This mergesort: inlined, 8-byte prefix | **148 ms** | **47 ms** | **51 ms** |
| Same, comparator through a function pointer | 177 ms | 56 ms | 69 ms |
| Same, function pointer, `strcmp` without the prefix | 276 ms | 174 ms | — |
| glibc `qsort` (not stable), function pointer | 153 ms | 81 ms | 96 ms |

Inlining is worth 15–25%. The prefix is worth more, up to 3× on short,
repetitive keys like names, because the cost of a text comparison is mostly
the cache miss on the way to the text, not the call. Reading and tokenizing
the same file takes about 500 ms, so that, not the sort, is where to look
next.

### End to end, on real data

`scripts/benchmark.sh`: the whole run (read, sort, write to `/dev/null`) of
the release build, best of 5, on an Apple M1 Max with Apple Clang 21.

| Data set | Column | Size | Records | Time |
|----------|--------|-----:|--------:|-----:|
| `movie_metadata.csv` | `movie_title` | 1.5 MB | 5,043 | 10 ms |
| `us-covid19-deaths-over-time.csv` | `tot_death` | 2.5 MB | 30,300 | 18 ms |
| `10000-Sales-Records.csv` | `Country` | 1.2 MB | 10,000 | 10 ms |
| `100000-Sales-Records.csv` | `Country` | 12.5 MB | 100,000 | 74 ms |
| `500000-Sales-Records.csv` | `Country` | 62.4 MB | 500,000 | 421 ms |
| `1000000-Sales-Records.csv` | `Country` | 124.8 MB | 1,000,000 | 874 ms |
| `2m-Sales-Records.csv` | `Country` | 249.6 MB | 2,000,000 | 1.78 s |

Time grows about linearly with size: roughly 140 MB/s throughout. See
[`data/`](data/) for where each data set comes from.

## Assumptions

- The input is UTF-8 or ASCII. Text compares byte by byte, as `strcmp` does,
  so `Zoo` sorts before `zoo`, and accented letters after `z`.
- The first non-blank line is the header. Every record has as many fields as
  the header.
- Column names match exactly, after trimming, and are case-sensitive. If two
  columns share a name, the first is used.
- A column is numeric only if *every* non-empty field in it is a number. A
  single `N/A` makes it text.
- A lone `\r` is not a line break; only `\n` and `\r\n` are.
- No record is longer than 2 GiB (`INT_MAX` bytes, for `printf`'s `%.*s`).

## Testing

`scripts/test.sh` (or `ctest`) runs:

- **`csv_reader` tests**: every case at chunk sizes of 1, 2, 3, 7, and 64 KiB,
  so fields, enclosures, escapes, and CRLFs are split across chunks at every
  possible point. Includes doubled enclosures, escapes in and out of
  enclosures, line breaks in enclosures, blank lines, other dialects,
  whitespace trimming, and unclosed enclosures.
- **`csv_table` tests**: the assignment's example by `food` and by
  `calories`; numeric and text detection; empty fields first; stability; keys
  that tie on their 8-byte prefix; no-break spaces; and errors. Two
  randomized tests sort 2,000 rows (more than one run, so merges run too)
  and compare against a plainly stable insertion sort.
- **App tests**: run `simpleCSVsorter` on `data/food.csv` and the
  [edge-case inputs](data/sanity/) and compare with
  [`data/expected/`](data/expected/); sort real data sets and check every
  record comes out in order; check that bad arguments, an empty file, an
  unknown column, and short records exit nonzero with nothing on standard
  output.
- **Example tests**: each program in `examples/`, against its expected output.

The tests are C17 like the rest, on a harness of about 150 lines
([`tests/test_harness.h`](tests/test_harness.h)), so the project needs only a
C compiler and nothing downloaded.

All pass under the `debug`, `release`, and `asan-ubsan` presets with GCC and
with Clang, with warnings as errors; `clang-tidy` is clean. Separately, on a
generated 50,000-row IMDB-like file (quoted titles with commas, quotes, and
line breaks; no-break spaces; empty fields), the output matched a Python
reference built on the `csv` module byte for byte, for all 28 columns.
