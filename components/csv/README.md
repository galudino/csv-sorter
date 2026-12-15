# `components/csv/`: the tokenizer

`csv_reader` reads a CSV one record at a time from a file descriptor. It reads
fixed-size chunks with `read(2)` and runs each byte through a finite-state
machine whose state lives in the reader, so a field, an enclosure, or an
escape can be split across chunks at any byte. Memory is one chunk plus the
longest record.

| | |
|---|---|
| **Target** | `csv_sorter::csv` |
| **Header** | [`csv_reader.h`](include/csv_sorter/csv_reader.h) |
| **Source** | [`csv_reader.c`](src/csv_reader.c) |
| **Key types** | `csv_reader`, `csv_dialect`, `csv_text`, `csv_state` |

```c
csv_reader reader;
status_code status =
    csv_reader_init(&reader, STDIN_FILENO, csv_dialect_default(), CSV_READER_DEFAULT_CHUNK_SIZE);

bool has_record = false;
while (status == STATUS_OK &&
       (status = csv_reader_next(&reader, &has_record)) == STATUS_OK && has_record) {
    for (size_t i = 0; i < reader.field_count; ++i) {
        csv_text field = csv_reader_field(&reader, i);   // unquoted, unescaped, trimmed
    }
    csv_text raw = csv_reader_record(&reader);           // the record exactly as read
}

csv_reader_deinit(&reader);
```

## States

| State | Meaning |
|-------|---------|
| `FIELD_START` | Before a field's first character; skipping spaces |
| `FIELD` | In a field without an enclosure |
| `FIELD_ESCAPE` | After an escape outside an enclosure |
| `ENCLOSURE` | Inside `"..."` |
| `ENCLOSURE_ESCAPE` | After an escape inside an enclosure |
| `ENCLOSURE_END` | After a `"` inside an enclosure: a doubled `""` or the end of it |

[`docs/tokenizer.md`](../../docs/tokenizer.md) has the full transition diagram,
end-of-input rules, dialects, and trimming.

## See also

- [`../../examples/read_records.c`](../../examples/read_records.c) · [`../../examples/custom_dialect.c`](../../examples/custom_dialect.c)
- [`../../tests/csv_reader_tests.cpp`](../../tests/csv_reader_tests.cpp): every case at chunk sizes from 1 byte up.
