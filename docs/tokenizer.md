# The tokenizer {#tokenizer}

[TOC]

csv_reader reads a CSV one record at a time from a file descriptor. It never
holds more than one chunk of input and one record, however big the file is.

## Chunks

csv_reader_next() fills a fixed-size chunk with `read(2)`, 64 KiB by default
(::CSV_READER_DEFAULT_CHUNK_SIZE), and runs each byte through a finite-state
machine. When the chunk runs out, it reads the next one and carries on.

The machine's state lives in the csv_reader, not on the stack, so a field, an
enclosure, a doubled <code>&quot;&quot;</code>, or an escape can be split across two chunks at any
byte: the next chunk picks up in the same state. The tests run every case
with chunks of 1, 2, 3, and 7 bytes to prove it.

A field's value grows in a text_buffer as its bytes arrive. The record's raw
text, which the sorter writes back out unchanged, is copied a span at a
time instead: from the start of the record to its line break, or to the end
of the chunk just before the chunk is overwritten.

## States

\dot "The tokenizer's states. Edges are labeled with the character read; d is the delimiter, q the enclosure, e the escape."
digraph states {
    rankdir=TB;
    size="9,11";
    nodesep=0.6;
    ranksep=0.7;
    node [shape=ellipse, style=filled, fillcolor="#eef3fb", fontname="Helvetica", fontsize=11];
    edge [fontname="Helvetica", fontsize=10, color="#5a6b85"];

    FIELD_START [fillcolor="#d7e6fa", penwidth=2];

    FIELD_START -> FIELD_START [label="d: end field\nspace, tab, \\r: skip\n\\n: end record"];
    FIELD_START -> ENCLOSURE [label="q"];
    FIELD_START -> FIELD_ESCAPE [label="e"];
    FIELD_START -> FIELD [label="other: append"];

    FIELD -> FIELD_START [label="d: end field\n\\n: end record"];
    FIELD -> FIELD_ESCAPE [label="e"];
    FIELD -> FIELD [label="other, q: append\n\\r: skip"];

    FIELD_ESCAPE -> FIELD [label="any: append"];

    ENCLOSURE -> ENCLOSURE_END [label="q"];
    ENCLOSURE -> ENCLOSURE_ESCAPE [label="e"];
    ENCLOSURE -> ENCLOSURE [label="other, d, \\n: append"];

    ENCLOSURE_ESCAPE -> ENCLOSURE [label="any: append"];

    ENCLOSURE_END -> ENCLOSURE [label="q: append q"];
    ENCLOSURE_END -> FIELD_START [label="d: end field\n\\n: end record"];
    ENCLOSURE_END -> FIELD_ESCAPE [label="e"];
    ENCLOSURE_END -> FIELD [label="other: append"];
}
\enddot

| State | Meaning |
|-------|---------|
| ::CSV_STATE_FIELD_START | Before a field's first character. Leading spaces and tabs are skipped. |
| ::CSV_STATE_FIELD | In a field without an enclosure. |
| ::CSV_STATE_FIELD_ESCAPE | After an escape outside an enclosure. The next character is literal. |
| ::CSV_STATE_ENCLOSURE | Inside an enclosure. Delimiters and line breaks are literal. |
| ::CSV_STATE_ENCLOSURE_ESCAPE | After an escape inside an enclosure. |
| ::CSV_STATE_ENCLOSURE_END | After a <code>&quot;</code> inside an enclosure. |

Two states exist only because input arrives in chunks:

- **::CSV_STATE_ENCLOSURE_END.** A <code>&quot;</code> inside an enclosure is ambiguous until
  the next byte is read. Another <code>&quot;</code> makes a doubled quote, which is one
  literal <code>&quot;</code> (RFC 4180); anything else means the first <code>&quot;</code> closed the
  enclosure. If the <code>&quot;</code> is a chunk's last byte, the answer is in the next
  chunk.
- **The escape states.** An escape at the end of a chunk must remember that
  the next chunk's first byte is literal.

Each handler compares the delimiter first, so a tab or space delimiter is
never taken for whitespace.

## End of input

| State at end of input | Result |
|-----------------------|--------|
| ::CSV_STATE_FIELD_START with no fields | No record: the input ended after a line break or blank lines. |
| ::CSV_STATE_ENCLOSURE or ::CSV_STATE_ENCLOSURE_ESCAPE | ::STATUS_PARSE_ERROR: an enclosure never closed. |
| ::CSV_STATE_FIELD_ESCAPE | The escape is kept as a literal character, and the record ends. |
| Anything else | The field and the record end, as at a line break. |

## Dialects

The structural characters are a csv_dialect; csv_dialect_default() gives
`,`, <code>&quot;</code>, and a backslash. Set the escape to `'\0'` to read backslashes literally,
as in Windows paths. csv_reader_init() rejects a dialect whose characters it
can't tell apart: a delimiter equal to the enclosure, an escape equal to
either, or any of them a line break. An escape equal to the enclosure is
refused because it would escape the closing enclosure too; the doubled <code>&quot;&quot;</code>
already covers that case.

\snippet custom_dialect.c dialect

## Trimming

Spaces and tabs **outside** an enclosure are trimmed from the ends of a
field, and **inside** one are kept:

| Input | Field |
|-------|-------|
| `  soup  ,` | `soup` |
| <code>&quot; pie &quot; ,</code> | ` pie ` |
| <code>&quot;ab&quot;cd,</code> | `abcd` (text after an enclosure joins the field) |
| <code>&quot;ef&quot; gh,</code> | `ef gh` |

csv_reader_push() marks whether each appended character is kept; the field's
length is cut back to the last kept character when it ends
(csv_reader_end_field()).

## Line breaks

`\n` ends a record. `\r` outside an enclosure is dropped, so `\r\n` reads the
same as `\n`; a lone `\r` is not a line break. csv_reader::record_line counts
lines from 1, including the ones inside enclosures, so an error can name the
line a bad record starts on.

## Reading in a loop

\snippet read_records.c reading
