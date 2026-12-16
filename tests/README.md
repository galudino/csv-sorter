# `tests/`: unit and app tests

Run everything with

```bash
scripts/test.sh            # or: ctest --preset debug
```

or from the VS Code test explorer.

| File | Tests |
|------|-------|
| [`csv_reader_tests.c`](csv_reader_tests.c) | The tokenizer, every case at chunk sizes of 1, 2, 3, 7 bytes and 64 KiB: enclosures, doubled quotes, escapes, CRLF, blank lines, trimming, dialects, line numbers, errors |
| [`csv_table_tests.c`](csv_table_tests.c) | The assignment's example; numbers vs. text; empty keys first; stability; keys at the 8-byte prefix boundary; no-break spaces; errors; randomized checks against a plainly stable reference sort |
| [`test_harness.h`](test_harness.h) · [`.c`](test_harness.c) | A small test harness: test-case tables, `CHECK`, `REQUIRE`, `CHECK_TEXT`, and `test_context()` for notes on failures |
| [`test_files.h`](test_files.h) · [`.c`](test_files.c) | `temporary_file`: feeds the reader through a real file descriptor and captures output |
| [`CMakeLists.txt`](CMakeLists.txt) | The unit-test executables, plus app tests that run `simpleCSVsorter` on [`../data/`](../data/) |

The tests are C17, like everything else, and need nothing downloaded. Each
test executable prints a `PASS` or `FAIL` line per test case, and on a
failure the file, line, expression, and, for text, both texts with escapes
shown:

```
csv_reader_tests.c:122: FAILED: result.records.data == expected
    with chunk_size = 7
    actual:   "[a][b]\n[c][d]\n"
    expected: "[a][b]\n[c][X]\n"
```

Give a test executable part of a test case's name to run only the cases that
match, or `--list` to list them:

```bash
build/debug/bin/csv_table_tests random
```

The app tests run `simpleCSVsorter` as the assignment does and check:

- its output against [`../data/expected/`](../data/expected/) for `food.csv`
  and the [sanity inputs](../data/sanity/);
- that the real data sets come out with every record and in order (checked
  with `sort -c`);
- that bad arguments, an empty file, a missing column, and short records exit
  nonzero with a message on stderr and nothing on stdout.

To debug one test case, use the **Debug csv_reader_tests** or **Debug
csv_table_tests** launch configuration and give it part of the test's name.
