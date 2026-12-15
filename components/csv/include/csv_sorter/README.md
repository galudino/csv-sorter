# `components/csv/include/csv_sorter/`

| Header | Declares |
|--------|----------|
| [`csv_reader.h`](csv_reader.h) | `csv_reader` and its functions (`csv_reader_init()`, `csv_reader_next()`, `csv_reader_field()`, `csv_reader_record()`, `csv_reader_deinit()`); `csv_dialect` and `csv_dialect_default()`; `csv_text`; `csv_state`; the chunk-size limits |

`csv_reader`'s fields are public, since `field_count` and `record_line` are
meant to be read. The rest is the tokenizer's state: read it while debugging,
but don't write it.
