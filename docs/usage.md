# Using simpleCSVsorter {#usage}

[TOC]

## Synopsis

```
simpleCSVsorter -c <column>
```

Reads a CSV from standard input and writes it to standard output, with its
records sorted by `<column>`, ascending. The header stays first.

| Flag | Meaning |
|------|---------|
| `-c <column>` | Column to sort by, as the header names it. Required. |

## Examples

Sort the assignment's example by a text column, then by a numeric one:

```bash
$ cat data/food.csv
food,calories,fat
soup,200,12
pie,500,25
celery,-10,0

$ simpleCSVsorter -c food < data/food.csv
food,calories,fat
celery,-10,0
pie,500,25
soup,200,12

$ simpleCSVsorter -c calories < data/food.csv
food,calories,fat
celery,-10,0
soup,200,12
pie,500,25
```

As the assignment runs it, with a pipe in and a redirect out:

```bash
cat movie_metadata.csv | simpleCSVsorter -c movie_title > sortedmovies.csv
```

## How fields compare

- **Numbers or text.** A column whose non-empty fields are all decimal
  numbers sorts by value, so `-10 < 9 < 200`. Any other column sorts byte by
  byte, as `strcmp` compares, so `200 < 9` there. One non-number, such as
  `N/A`, makes the whole column text. `inf`, `nan`, and hexadecimal are not
  numbers here.
- **Empty fields first**, in their input order. A field of only whitespace,
  or <code>&quot;&quot;</code>, is empty.
- **Stable.** Records whose fields are equal keep their input order.
- **Whitespace** at the ends of a field doesn't count, including U+00A0
  (no-break space), which the IMDB data set leaves after every title.
- **Case matters**, as in `strcmp`: `Zoo` sorts before `zoo`, and letters
  outside ASCII, such as `É`, after `z`.

## What's written

The header, then each record **exactly as it was read**: same enclosures,
same spacing, same escapes. A record whose enclosed fields hold line breaks
is written across the same lines. CRLF line breaks become LF.

## The CSV it reads

The tokenizer follows [RFC 4180](https://www.rfc-editor.org/rfc/rfc4180),
with a few extensions; @ref tokenizer has the details.

- Fields are separated by `,`. A field holding `,`, <code>&quot;</code>, or a line break is
  enclosed in <code>&quot;</code>, and a <code>&quot;</code> inside it is doubled: <code>&quot;say &quot;&quot;hi&quot;&quot;&quot;</code>.
- A backslash escapes the next character, in or out of an enclosure: `a\,b` is one
  field.
- Blank lines are skipped. The first record is the header.
- Every record must have as many fields as the header.

## Errors

On any error, `simpleCSVsorter` prints the reason to standard error, writes
nothing to standard output, and exits with status 1.

| Message | Cause |
|---------|-------|
| `Usage: ...` | `-c` or its column name is missing, or there are other arguments. |
| `The input is empty: expected a header record.` | Standard input had nothing but blank lines. |
| `The header has no column named '...'.` | No header field, trimmed, matches the name exactly. |
| `Line N: expected X fields, as in the header, but found Y.` | A record has too few or too many fields. |
| `Line N: the input ends inside an enclosed field.` | An enclosure was opened on line N and never closed. |

## Exit status

| Status | Meaning |
|--------|---------|
| 0 | The sorted CSV was written. |
| 1 | Bad arguments, bad input, or a failed read, allocation, or write. |
