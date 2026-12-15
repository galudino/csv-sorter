# `components/`: the libraries

Each component is a static library with its headers in
`include/csv_sorter/` and its sources in `src/`. Each module is a set of
typedef'd structs with functions that take the instance first; functions that
can fail return a `status_code`.

| Component | Target | Headers | Contents |
|-----------|--------|---------|----------|
| [`support/`](support/) | `csv_sorter::support` | `status_code.h`, `text_buffer.h` | Status codes; the growable byte array |
| [`csv/`](csv/) | `csv_sorter::csv` | `csv_reader.h` | The chunked, record-at-a-time CSV tokenizer |
| [`table/`](table/) | `csv_sorter::table` | `csv_table.h`, `mergesort.h` | Records and their keys in memory; the mergesort |

Dependencies run one way: `table` uses `csv`, and both use `support`.

```cmake
target_link_libraries(my_program PRIVATE csv_sorter::table)  # brings csv and support
```

```c
#include <csv_sorter/csv_table.h>
```

## See also

- [`../docs/mainpage.md`](../docs/mainpage.md): how a run moves through the components.
- [`../examples/`](../examples/): each component's API in a small program.
