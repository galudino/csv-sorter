# `examples/`: small programs that use the library

Each is built with the project and run by `ctest`, which checks its output,
so none of them can go stale. The Doxygen reference shows their source under
**Examples**, and quotes parts of them in the API docs.

| Example | Shows | Run it (from the repository root) |
|---------|-------|-----------------------------------|
| [`read_records.c`](read_records.c) | Reading a file record by record; fields; line numbers; small chunks | `build/debug/bin/read_records data/sanity/noble_gases.csv 7` |
| [`custom_dialect.c`](custom_dialect.c) | A `;`-separated, `'`-quoted dialect with no escape, read through a pipe | `build/debug/bin/custom_dialect` |
| [`sort_file.c`](sort_file.c) | Loading, sorting, and writing with `csv_table`; reporting errors by line | `build/debug/bin/sort_file data/food.csv calories` |
| [`text_buffer_basics.c`](text_buffer_basics.c) | Appending to, terminating, and clearing a `text_buffer` | `build/debug/bin/text_buffer_basics` |

`sort_file` writes `<name>-sorted-<column>.csv` next to its input, the naming
Project 1 uses: it's the per-file step of the multiprocess sorter. A third
argument names the output instead; `scripts/example.sh sort_file <file>
<column>` uses that to put it in `data/sorted/sort_file/`.

```bash
scripts/example.sh read_records data/food.csv 1
scripts/example.sh sort_file data/sanity/noble_gases.csv atomic_mass
```

Lines such as `// [reading]` mark the parts the docs quote with `\snippet`;
keep them around any code you move.
