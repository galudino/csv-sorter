# `data/`: test inputs and benchmark data

| Where | Contents |
|-------|----------|
| [`food.csv`](food.csv) | The assignment's example: `food,calories,fat` |
| [`sanity/`](sanity/) | Small hand-made inputs, each one an edge case (below) |
| [`expected/`](expected/) | What `simpleCSVsorter` must print for the app tests, byte for byte |
| [`benchmark/`](benchmark/) | Real data sets, from 100 records to 2 million |
| `sorted/` | Output of [`scripts/sort.sh`](../scripts/sort.sh) and the VS Code **Run App** tasks; ignored by git |

## `sanity/`

| File | Tests |
|------|-------|
| `empty.csv` | An empty file: no header, so the sorter must fail |
| `no_tokens.csv` | One line, ` Notokenstofind `, with no delimiters or line break: a header with one column and no records |
| `too_many_cols.csv` | A 4-column header over rows of 3 fields: the sorter must report line 2 |
| `noble_gases.csv` | Six elements, with a quoted header name; sorts as text (`chemical_symbol`) or as numbers (`atomic_mass`) |

## `benchmark/`

Real data, not generated. The small ones are in git; the large ones are not
(GitHub refuses files over 100 MB, and the history would keep every copy), so
[`scripts/fetch_data.sh`](../scripts/fetch_data.sh) gets them.
[`SHA256SUMS`](benchmark/SHA256SUMS) records every file's checksum.

| File | Records | Size | In git | Source |
|------|--------:|-----:|:------:|--------|
| `100-Sales-Records.csv` | 100 | 13 KB | yes | [E for Excel sample data][sales] |
| `1000-Sales-Records.csv` | 1,000 | 124 KB | yes | 〃 |
| `5000-Sales-Records.csv` | 5,000 | 623 KB | yes | 〃 |
| `10000-Sales-Records.csv` | 10,000 | 1.2 MB | yes | 〃 |
| `50000-Sales-Records.csv` | 50,000 | 6.2 MB | no | 〃 |
| `100000-Sales-Records.csv` | 100,000 | 12 MB | no | 〃 |
| `500000-Sales-Records.csv` | 500,000 | 62 MB | no | 〃 |
| `1000000-Sales-Records.csv` | 1,000,000 | 125 MB | no | 〃 |
| `2m-Sales-Records.csv` | 2,000,000 | 250 MB | no | 〃 |
| `us-covid19-deaths-over-time.csv` | 30,300 | 2.5 MB | yes | CDC, *United States COVID-19 Cases and Deaths by State over Time* (data.cdc.gov `9mfq-cb36`); a U.S. government work, in the public domain. The CDC has since taken the data set down, so this copy is kept here. |
| `movie_metadata.csv` | 5,043 | 1.5 MB | no | The IMDB 5000 data set the course used; not ours to redistribute, so copy it in with `--from` |

[sales]: https://excelbianalytics.com/wp/downloads-18-sample-csv-files-data-sets-for-testing-sales/

```bash
scripts/fetch_data.sh                      # download the large sales records (~450 MB)
scripts/fetch_data.sh --from ~/course/csv  # or copy any of them from a folder you have
```

The sales records mix line endings (some files are CRLF, some LF), which is
real-world input the sorter should handle. [`.gitattributes`](../.gitattributes)
keeps git from changing those bytes.

## Sorting one

```bash
scripts/sort.sh data/benchmark/1000-Sales-Records.csv "Total Profit"
# Sorted data/benchmark/1000-Sales-Records.csv by 'Total Profit' in 0.007s (debug):
#   data/sorted/simpleCSVsorter/1000-Sales-Records__Total-Profit__2026-12-15__19-51-47.985.csv
```

Outputs are named `<file>__<column>__<YYYY-MM-DD__HH-MM-SS.sss>.csv` under a
folder for the program that wrote them, so runs never overwrite each other.
