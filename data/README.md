# `data/`: test inputs

| File | Contents |
|------|----------|
| [`food.csv`](food.csv) | The assignment's example: `food,calories,fat` |
| [`food-sorted-food.csv`](food-sorted-food.csv) | Its expected output sorted by `food` (text) |
| [`food-sorted-calories.csv`](food-sorted-calories.csv) | Its expected output sorted by `calories` (numbers) |
| [`movies.csv`](movies.csv) | 100 rows shaped like the IMDB `movie_metadata.csv`: the same 28 columns, with quoted titles, line breaks in fields, no-break spaces, and empty fields |

The app tests compare `simpleCSVsorter`'s output with the `food-sorted-*`
files. `movies.csv` comes from
[`scripts/generate_movies.py`](../scripts/generate_movies.py), which can write
bigger files into `data/generated/` (ignored by git).

```bash
../build/debug/bin/simpleCSVsorter -c movie_title < movies.csv
```

The real IMDB data set isn't included: it isn't ours to redistribute.
