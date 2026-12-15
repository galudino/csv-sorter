# csv-sorter {#mainpage}

Sorts a CSV from standard input by one column and writes it to standard
output. A redo of Rutgers 01:198:214 (Systems Programming) Project 0,
*Simple CSV Sorter*, from Fall 2018, in C17 with POSIX `read(2)`. The source
is on [GitHub](https://github.com/galudino/csv-sorter).

```bash
cat movie_metadata.csv | simpleCSVsorter -c movie_title > sorted.csv
```

## Where to start

| If you want to... | Read |
|-------------------|------|
| Run the program | @ref usage |
| See how the tokenizer reads a CSV in chunks | @ref tokenizer |
| See how rows are keyed and sorted, and why it's fast | @ref sorting |
| Use the library from your own code | @ref examples_page, then the @ref csv and @ref table topics |
| Build, test, and work on the code | @ref developing |

## Components

Each component is a static library with its own headers under
`include/csv_sorter/`. Each module is a set of typedef'd structs with
functions that take the instance first (`csv_reader *self`, or
`const csv_reader *self` when they don't change it). Functions that can fail
return a ::status_code.

| Topic | Headers | Contents |
|-------|---------|----------|
| @ref support | status_code.h, text_buffer.h | Status codes, and the growable byte array everything is stored in |
| @ref csv | csv_reader.h | csv_reader: a record-at-a-time tokenizer over a file descriptor |
| @ref table | csv_table.h, mergesort.h | csv_table: records and their sort keys; csv_rows_mergesort() |
| @ref app | main.c | `simpleCSVsorter`, the command-line program |

\dot "How the components depend on each other"
digraph components {
    rankdir=LR;
    node [shape=box, style="rounded,filled", fillcolor="#eef3fb", fontname="Helvetica", fontsize=11];
    edge [color="#5a6b85"];
    app     [label="app\nsimpleCSVsorter"];
    table   [label="table\ncsv_table, mergesort"];
    csv     [label="csv\ncsv_reader"];
    support [label="support\nstatus_code, text_buffer"];
    app -> table -> csv -> support;
    table -> support;
}
\enddot

## How a run goes

1. main() opens a csv_reader on standard input, with
   csv_dialect_default() and 64 KiB chunks.
2. csv_table_load() reads the header, finds the column, then reads each
   record: its raw text and its trimmed sort key go into one buffer, and a
   32-byte csv_row records where they are.
3. Once every record is read, the column is classed as numbers or text, and
   each row's key is put in the row: a `double`, or the key's first 8 bytes.
4. csv_table_sort() runs csv_rows_mergesort(): stable, with the comparison
   inlined.
5. csv_table_write() prints the header, then each record as it was read.

Nothing is written until everything is read and sorted, so a bad input
leaves standard output empty.

## What comes next

Project 1 sorts every CSV in a directory tree, forking a process per file
and per directory; Project 2 does the same with threads and merges every
file into one. Both reuse the csv and table components as they are: see
`sort_file.c` in @ref examples_page for the per-file step.
