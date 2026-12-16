# `data/sanity/`: edge-case inputs

Small hand-made files, each one an edge case the sorter must handle. The app
tests in [`tests/CMakeLists.txt`](../../tests/CMakeLists.txt) run each one.

| File | Contents | `simpleCSVsorter` |
|------|----------|-------------------|
| [`empty.csv`](empty.csv) | Nothing | Fails: no header |
| [`no_tokens.csv`](no_tokens.csv) | ` Notokenstofind `, no line break | `-c Notokenstofind` prints the header alone; any other name fails, including `notokenstofind` (names are case-sensitive) |
| [`too_many_cols.csv`](too_many_cols.csv) | A 4-column header over 3-field rows | Fails, naming line 2 |
| [`noble_gases.csv`](noble_gases.csv) | Six elements; one quoted header name | Sorts by any column, as text or numbers |

See also: [`../expected/`](../expected/), [`../README.md`](../README.md).
