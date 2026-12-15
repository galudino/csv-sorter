# `components/support/`: status codes and byte buffers

What the other components are built from.

| | |
|---|---|
| **Target** | `csv_sorter::support` |
| **Headers** | [`status_code.h`](include/csv_sorter/status_code.h) · [`text_buffer.h`](include/csv_sorter/text_buffer.h) |
| **Sources** | [`status_code.c`](src/status_code.c) · [`text_buffer.c`](src/text_buffer.c) |

## `status_code`

Library functions that can fail return a `status_code` instead of exiting or
printing, so the caller decides what to say. `status_code_string()` gives a
short description of each.

## `text_buffer`

A growable array of bytes: `data`, `length`, `capacity`. Capacity doubles as
it fills, so appending is amortized O(1), and `text_buffer_clear()` keeps the
capacity, so a buffer reused for every record stops allocating once it fits
the longest one. `text_buffer_push()` is `static inline`, since the tokenizer
calls it for nearly every byte. It isn't NUL-terminated unless you push the
terminator.

```c
text_buffer buffer;
text_buffer_init(&buffer);                       // empty, nothing allocated
text_buffer_append(&buffer, "pie", 3);
text_buffer_push(&buffer, '\0');                  // now buffer.data is "pie"
text_buffer_deinit(&buffer);
```

## See also

- [`../../examples/text_buffer_basics.c`](../../examples/text_buffer_basics.c)
