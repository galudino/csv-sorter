# `components/table/src/`

| Source | Implements |
|--------|------------|
| [`csv_table.c`](csv_table.c) | Loading records, trimming keys (including U+00A0), choosing numbers or text, packing key prefixes, writing |
| [`mergesort.c`](mergesort.c) | The assignment's own mergesort: insertion-sorted runs of 32, then bottom-up merges between the rows and one scratch array |

The comparison, `row_before()` in `mergesort.c`, is `static inline`, so it's
compiled into the sort's loops instead of being called through a function
pointer as `qsort`'s comparator is.
