///
/// \file       mergesort.c
/// \ingroup    table
/// \brief      Stable mergesort of CSV rows by their sort keys.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/mergesort.h>

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/// Runs this long are insertion-sorted before merging begins.
#define MERGESORT_RUN_LENGTH ((size_t)32)

/// Number of key bytes a text key packs into its row.
#define KEY_PREFIX_LENGTH ((uint32_t)sizeof(uint64_t))

///
/// \brief      Check whether one row sorts before another.
///
/// \details    Inlined into the sort's inner loops, which a comparator
///             called through a function pointer, as with qsort(), can't be.
///             For text keys, the 8-byte prefixes in the rows settle most
///             comparisons; strcmp() reads the table's text only when the
///             prefixes tie.
///
/// \param      a           First row.
/// \param      b           Second row.
/// \param      text        Text the rows' key offsets refer to.
/// \param      kind        How keys compare.
///
/// \return     True if a sorts strictly before b.
///
static inline bool row_before(const csv_row *a, const csv_row *b, const char *text,
                              csv_key_kind kind) {
    // Empty keys sort first.
    if (a->key_length == 0 || b->key_length == 0) {
        return a->key_length == 0 && b->key_length != 0;
    }

    if (kind == CSV_KEY_NUMBER) {
        return a->key.number < b->key.number;
    }

    if (a->key.prefix != b->key.prefix) {
        return a->key.prefix < b->key.prefix;
    }

    // Equal prefixes, and one key ends inside them: its zero padding
    // matched the other key's bytes, so the keys are equal.
    if (a->key_length < KEY_PREFIX_LENGTH || b->key_length < KEY_PREFIX_LENGTH) {
        return false;
    }

    return strcmp(text + a->key_offset + KEY_PREFIX_LENGTH,
                  text + b->key_offset + KEY_PREFIX_LENGTH) < 0;
}

///
/// \brief      Insertion-sort a short run of rows in place, stably.
///
/// \param      rows        Rows to sort.
/// \param      count       Number of rows.
/// \param      text        Text the rows' key offsets refer to.
/// \param      kind        How keys compare.
///
static void insertion_sort(csv_row *rows, size_t count, const char *text, csv_key_kind kind) {
    for (size_t i = 1; i < count; ++i) {
        const csv_row row = rows[i];
        size_t j = i;

        // Moving only past rows that sort strictly after keeps ties in order.
        while (j > 0 && row_before(&row, &rows[j - 1], text, kind)) {
            rows[j] = rows[j - 1];
            --j;
        }

        rows[j] = row;
    }
}

///
/// \brief      Merge two adjacent sorted runs into another array.
///
/// \details    Merges source[left, middle) and source[middle, right) into
///             destination[left, right).
///
/// \param      source      Rows holding both runs.
/// \param      left        Start of the first run.
/// \param      middle      End of the first run and start of the second.
/// \param      right       End of the second run.
/// \param      destination Rows to merge into.
/// \param      text        Text the rows' key offsets refer to.
/// \param      kind        How keys compare.
///
static void merge(const csv_row *source, size_t left, size_t middle, size_t right,
                  csv_row *destination, const char *text, csv_key_kind kind) {
    // The runs are already in order, as in presorted input: copy them.
    if (middle == right || !row_before(&source[middle], &source[middle - 1], text, kind)) {
        memcpy(destination + left, source + left, (right - left) * sizeof *source);
        return;
    }

    size_t i = left;
    size_t j = middle;
    size_t k = left;

    while (i < middle && j < right) {
        // Taking from the second run only when it sorts strictly first keeps
        // ties in order.
        if (row_before(&source[j], &source[i], text, kind)) {
            destination[k++] = source[j++];
        } else {
            destination[k++] = source[i++];
        }
    }

    memcpy(destination + k, source + i, (middle - i) * sizeof *source);
    k += middle - i;
    memcpy(destination + k, source + j, (right - j) * sizeof *source);
}

///
/// \brief      Get the end of a run, without overflow.
///
/// \param      start       Start of the run.
/// \param      length      Length of the run.
/// \param      count       Number of rows.
///
/// \return     start + length, or count if that is smaller.
///
static size_t run_end(size_t start, size_t length, size_t count) {
    return length < count - start ? start + length : count;
}

status_code csv_rows_mergesort(csv_row *rows, size_t count, const char *text, csv_key_kind kind) {
    // Allocate first, so that failing leaves the rows untouched.
    csv_row *buffer = NULL;
    if (count > MERGESORT_RUN_LENGTH) {
        buffer = malloc(count * sizeof *buffer);
        if (buffer == NULL) {
            return STATUS_OUT_OF_MEMORY;
        }
    }

    for (size_t start = 0; start < count; start += MERGESORT_RUN_LENGTH) {
        const size_t end = run_end(start, MERGESORT_RUN_LENGTH, count);
        insertion_sort(rows + start, end - start, text, kind);
    }

    // Bottom-up: each pass merges pairs of runs from one array into the
    // other, doubling the run length, so no pass copies rows back.
    csv_row *source = rows;
    csv_row *destination = buffer;

    for (size_t width = MERGESORT_RUN_LENGTH; width < count; width *= 2) {
        for (size_t left = 0; left < count; left = run_end(left, width * 2, count)) {
            const size_t middle = run_end(left, width, count);
            const size_t right = run_end(middle, width, count);
            merge(source, left, middle, right, destination, text, kind);
        }

        csv_row *const swapped = source;
        source = destination;
        destination = swapped;
    }

    if (source != rows) {
        memcpy(rows, source, count * sizeof *rows);
    }

    free(buffer);
    return STATUS_OK;
}
