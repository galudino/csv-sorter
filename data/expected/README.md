# `data/expected/`: expected outputs

What `simpleCSVsorter -c <column> < <input>` must print, byte for byte. The
app tests compare against these with `cmp`.

| File | Input | Column |
|------|-------|--------|
| [`food-sorted-food.csv`](food-sorted-food.csv) | [`../food.csv`](../food.csv) | `food` (text) |
| [`food-sorted-calories.csv`](food-sorted-calories.csv) | [`../food.csv`](../food.csv) | `calories` (numbers) |
| [`noble_gases-sorted-chemical_symbol.csv`](noble_gases-sorted-chemical_symbol.csv) | [`../sanity/noble_gases.csv`](../sanity/noble_gases.csv) | `chemical_symbol` (text) |
| [`noble_gases-sorted-atomic_mass.csv`](noble_gases-sorted-atomic_mass.csv) | [`../sanity/noble_gases.csv`](../sanity/noble_gases.csv) | `atomic_mass` (numbers) |
| [`no_tokens-sorted-Notokenstofind.csv`](no_tokens-sorted-Notokenstofind.csv) | [`../sanity/no_tokens.csv`](../sanity/no_tokens.csv) | `Notokenstofind`: the header alone, now ending in a line break |

See also: [`../README.md`](../README.md).
