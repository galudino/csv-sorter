# `app/`: the `simpleCSVsorter` program

The command-line program the assignment asks for. It reads a CSV from standard
input, sorts its records by the column named with `-c`, and writes the result
to standard output.

```bash
cat data/food.csv | ../build/debug/bin/simpleCSVsorter -c calories
```

| File | Contents |
|------|----------|
| [`main.c`](main.c) | Argument parsing, error reporting, and the load, sort, write sequence |
| [`CMakeLists.txt`](CMakeLists.txt) | The `simple_csv_sorter` target, written out as `simpleCSVsorter` |

`main.c` is deliberately thin: all the work is in the
[components](../components/), so Projects 1 and 2 can reuse it with a
different `main`. It reads everything before writing anything, so a bad input
leaves standard output empty.

## See also

- [`docs/usage.md`](../docs/usage.md): flags, ordering rules, error messages.
- [`tests/CMakeLists.txt`](../tests/CMakeLists.txt): the app tests, which run this program.
