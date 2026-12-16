# `components/table/`: records, keys, and the sort

`csv_table` holds a whole CSV in memory and sorts it by one column, with a
stable mergesort whose comparison is inlined.

| | |
|---|---|
| **Target** | `csv_sorter::table` |
| **Headers** | [`csv_table.h`](include/csv_sorter/csv_table.h) · [`mergesort.h`](include/csv_sorter/mergesort.h) |
| **Sources** | [`csv_table.c`](src/csv_table.c) · [`mergesort.c`](src/mergesort.c) |
| **Key types** | `csv_table`, `csv_row`, `csv_key_kind` |

```c
csv_table table;
csv_table_init(&table);

status_code status = csv_table_load(&table, &reader, "movie_title");  // header, records, keys
if (status == STATUS_OK) {
    status = csv_table_sort(&table);                                  // stable, empty keys first
}
if (status == STATUS_OK) {
    status = csv_table_write(&table, stdout);                         // records as they were read
}

csv_table_deinit(&table);
```

## How it's stored

All text lives in one buffer: the header's raw text, then each record's raw
text followed by its sort key. A `csv_row` (32 bytes) refers to it by offset
and carries the key itself: a `double` for a numeric column, or the key's
first 8 bytes, big-endian, for a text column, so most comparisons never touch
the text.

| Column | Kind | Compared by |
|--------|------|-------------|
| Every non-empty key is a decimal number | `CSV_KEY_NUMBER` | Value |
| Anything else | `CSV_KEY_TEXT` | 8-byte prefix, then `strcmp` on the rest |

[`docs/sorting.md`](../../docs/sorting.md) explains why the prefix is exact,
and has the timings behind inlining.

## See also

- [`../../examples/sort_file.c`](../../examples/sort_file.c): the per-file step Project 1 needs.
- [`../../tests/csv_table_tests.c`](../../tests/csv_table_tests.c): ordering, stability, and randomized checks against a plainly stable reference sort.
