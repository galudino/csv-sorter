# `tests/`: unit and app tests

Run everything with

```bash
ctest --preset debug
```

or from the VS Code test explorer.

| File | Tests |
|------|-------|
| [`csv_reader_tests.cpp`](csv_reader_tests.cpp) | The tokenizer, every case at chunk sizes of 1, 2, 3, 7 bytes and 64 KiB: enclosures, doubled quotes, escapes, CRLF, blank lines, trimming, dialects, line numbers, errors |
| [`csv_table_tests.cpp`](csv_table_tests.cpp) | The assignment's example; numbers vs. text; empty keys first; stability; keys at the 8-byte prefix boundary; no-break spaces; errors; randomized checks against `std::ranges::stable_sort` |
| [`test_files.hpp`](test_files.hpp) | `temporary_file`: feeds the reader through a real file descriptor and captures output |
| [`CMakeLists.txt`](CMakeLists.txt) | The doctest executable, plus app tests that run `simpleCSVsorter` on [`../data/`](../data/) |

The tests are C++20 with [doctest](https://github.com/doctest/doctest), which
CMake fetches. They call the C API directly; the C headers have `extern "C"`
guards.

To debug one test case, use the **Debug csv_sorter_tests** launch
configuration and give it the test's name.
