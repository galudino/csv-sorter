# `scripts/`: helper scripts

| Script | Does |
|--------|------|
| [`generate_movies.py`](generate_movies.py) | Writes a CSV shaped like the IMDB `movie_metadata.csv`, with as many rows as you ask for |

```bash
scripts/generate_movies.py 100000 > data/generated/movies-100000.csv   # seed defaults to 214
scripts/generate_movies.py 100000 7 > other.csv                        # another seed
```

The columns, their order, and their types match the assignment's listing. The
values are random but carry the quirks a sorter has to handle: titles with
commas, quotes, and line breaks; a no-break space after every title, as in the
real data; empty numeric fields; and names that differ only in case or
leading space. Use it for Project 2's timing runs, which need many files of
many sizes. In VS Code, the **Data: Generate Movies CSV** task runs it.
