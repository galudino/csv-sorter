# `components/csv/src/`

| Source | Implements |
|--------|------------|
| [`csv_reader.c`](csv_reader.c) | The state machine, chunk reading, and the record and field accessors |

Reading order, top to bottom:

1. `dialect_is_valid()` and `csv_reader_init()`.
2. `csv_reader_fill()`: one `read(2)`, retried on `EINTR`.
3. `csv_reader_push()` and `csv_reader_end_field()`: appending to the current
   field, and trimming and terminating it.
4. `csv_reader_step_field_start()`, `csv_reader_step_field()`, and
   `csv_reader_step()`: the state machine, one handler per busy state.
5. `csv_reader_end_input()`: what each state means when the input runs out.
6. `csv_reader_next()`: the loop over chunks, and copying the record's raw
   text a span at a time.
