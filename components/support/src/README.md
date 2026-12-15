# `components/support/src/`

| Source | Implements |
|--------|------------|
| [`status_code.c`](status_code.c) | `status_code_string()` |
| [`text_buffer.c`](text_buffer.c) | Allocation and growth: `text_buffer_reserve()` grows to at least double the capacity, at least 64 bytes, and checks for overflow |
