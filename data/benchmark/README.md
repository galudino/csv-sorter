# `data/benchmark/`: real data sets

Real data from 100 records to 2 million. Files up to 10,000 records, and the
COVID-19 data, are in git; get the rest with
[`scripts/fetch_data.sh`](../../scripts/fetch_data.sh). The table of sources
and sizes is in [`../README.md`](../README.md#benchmark).

| File | Contents |
|------|----------|
| `*-Sales-Records.csv` | Sales orders: `Region,Country,Item Type,...,Total Profit`; 14 columns, text, dates, and numbers |
| [`us-covid19-deaths-over-time.csv`](us-covid19-deaths-over-time.csv) | Cases and deaths by U.S. state and day, from the CDC; many empty fields |
| `movie_metadata.csv` | The IMDB 5000 data set from the course (not in git) |
| [`SHA256SUMS`](SHA256SUMS) | Checksums of every file, in or out of git |

```bash
scripts/benchmark.sh     # time the release build on each file present
```

See also: [`../../scripts/README.md`](../../scripts/README.md).
