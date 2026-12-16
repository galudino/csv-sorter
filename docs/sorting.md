# Keys and sorting {#sorting}

[TOC]

## Where the records live

Sorting needs every record in memory at once, so csv_table_load() puts them
in one text_buffer, csv_table::text:

```
| header | record 0 | key 0 \0 | record 1 | key 1 \0 | ... |
```

Each record's raw text is followed by its sort key: the field in the sort
column, trimmed, and NUL-terminated for `strtod` and `strcmp`. A csv_row
points into the buffer by **offset**, not by pointer, because the buffer
moves each time it grows. On a 95 MB input, peak memory is 120 MB.

## Keys in the row

A csv_row is 32 bytes. Besides its offsets and lengths, it holds the key
itself, in the form that compares fastest:

| Column kind | csv_row::key holds | Compared by |
|-------------|----------------------|-------------|
| ::CSV_KEY_NUMBER | the key as a `double`, parsed once per row | `<` on doubles |
| ::CSV_KEY_TEXT | the key's first 8 bytes, big-endian, zero-padded, in a `uint64_t` | `<` on integers; `strcmp` on the rest only when those tie |

The kind is chosen after every record is read (csv_table_prepare_keys()):
numbers if every non-empty key parses as a decimal number (parse_number()),
text otherwise.

### Why the 8-byte prefix is exact

`strcmp` compares bytes as `unsigned char`, from the first byte on. Packing
the first 8 bytes big-endian puts the first byte in the most significant
position, so comparing the two integers compares those bytes in the same
order `strcmp` would. Zero padding stands for the end of a shorter key, just
as its NUL terminator would.

When two prefixes are equal:

- If either key is **shorter than 8 bytes**, its padding matched the other
  key's bytes, and a key has no NUL inside it, so both keys end at the same
  place: they're equal.
- Otherwise, the first 8 bytes match, and `strcmp` decides from byte 8 on.

`csv_table_tests.c` checks the cases at the boundary: keys of 7, 8, 9, and
10 bytes sharing a prefix.

## Mergesort

csv_rows_mergesort() is a bottom-up mergesort:

1. Insertion-sort runs of 32 rows in place.
2. Merge pairs of runs from the rows into a scratch array, then back,
   doubling the run length each pass. Neither array is copied back between
   passes; they swap roles.
3. If the last pass left the rows in the scratch array, copy them back.

Two shortcuts: when a run's last row doesn't sort after the next run's
first, the two are already in order, and the merge is a `memcpy`; and the
scratch array is allocated before anything moves, so a failed allocation
leaves the rows as they were.

**Why mergesort.** The assignment asks for it, and the sort must be stable:
empty fields go first *in their input order*, and so do equal keys. `qsort`
makes no such promise, and glibc's is an introsort, which isn't stable.

## Inlining the comparison

row_before() is `static inline`, so the compiler builds it into the sort's
loops. `qsort` and the like take the comparison as a function pointer and
call it every time, which costs a call and blocks optimization across it.

Sort times alone, on 400,000 rows (95 MB, generated to look like the IMDB
data, measured in a cloud container), best of 5, `-O3`, GCC 13:

| Sort | `movie_title` | `director_name` | `gross` (number) |
|------|--------------:|----------------:|-----------------:|
| csv_rows_mergesort(): inlined, 8-byte prefix | **148 ms** | **47 ms** | **51 ms** |
| Same, comparison through a function pointer | 177 ms | 56 ms | 69 ms |
| Same, function pointer, `strcmp` without the prefix | 276 ms | 174 ms | — |
| glibc `qsort` (not stable), function pointer | 153 ms | 81 ms | 96 ms |

Inlining is worth 15–25%. The prefix is worth more, up to 3× on short,
repetitive keys such as names: comparing two strings costs mostly the cache
misses on the way to them, not the call. Reading and tokenizing the same
file takes about 500 ms, so that, not the sort, is where to look next.

## Writing

csv_table_write() prints the header and then each row's raw text with
`fprintf` and a `%.*s` conversion, as the assignment asks for `printf`. Record lengths are
capped at `INT_MAX` (::STATUS_RECORD_TOO_LONG) because `%.*s` takes an
`int`.

## Using it

\snippet sort_file.c sorting
