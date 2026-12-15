///
/// \file       csv_table.h
/// \ingroup    table
/// \brief      A CSV held in memory, sortable by one column.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#ifndef CSV_SORTER_CSV_TABLE_H
#define CSV_SORTER_CSV_TABLE_H

#include <csv_sorter/csv_reader.h>
#include <csv_sorter/status_code.h>
#include <csv_sorter/text_buffer.h>

#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/// \addtogroup table
/// @{

///
/// \brief      How a column's keys compare.
///
typedef enum csv_key_kind {
    CSV_KEY_NUMBER, ///< As numbers. Chosen when every non-empty key is one.
    CSV_KEY_TEXT,   ///< Byte by byte, as strcmp() compares them.
} csv_key_kind;

///
/// \brief      One record, with its sort key.
///
/// \details    The key's first bytes, or its value as a number, live in the
///             row itself, so most comparisons don't touch the table's text
///             at all. Rows are 32 bytes on 64-bit targets.
///
typedef struct csv_row {
    size_t record_offset; ///< Offset of the record's raw text in the table's text.
    size_t key_offset;    ///< Offset of the sort key, NUL-terminated, in the table's text.

    ///
    /// \brief      The sort key, ready to compare.
    ///
    union {
        double number;   ///< For CSV_KEY_NUMBER: the key's value.
        uint64_t prefix; ///< For CSV_KEY_TEXT: the key's first 8 bytes, big-endian,
                         ///< zero-padded, so integer order is strcmp() order.
    } key;

    uint32_t record_length; ///< Length of the record's raw text.
    uint32_t key_length;    ///< Length of the sort key; 0 if the field is empty.
} csv_row;

///
/// \brief      A header and its records, sortable by one column.
///
/// \details    All text lives in one buffer: the header's raw text, then
///             each record's raw text followed by its sort key. Rows refer
///             to it by offset, since the buffer moves as it grows.
///
///             @ref sorting explains how keys are stored and compared.
///
/// \par Example
///             Load, sort, and write a file, from sort_file.c:
///
/// \snippet    sort_file.c sorting
///
typedef struct csv_table {
    text_buffer text;      ///< Raw text of the header and records, and each sort key.
    size_t header_length;  ///< Length of the header's raw text, at offset 0.
    size_t column_count;   ///< Number of fields in the header, and in every record.
    size_t sort_column;    ///< Index of the column to sort by.
    csv_key_kind key_kind; ///< How sort keys compare.

    csv_row *rows;       ///< One per record, in input order until sorted.
    size_t row_count;    ///< Number of rows.
    size_t row_capacity; ///< Number of rows allocated.
} csv_table;

///
/// \brief      Initialize an empty table, without allocating.
///
/// \param      self        Table to initialize.
///
void csv_table_init(csv_table *self);

///
/// \brief      Release a table's memory.
///
/// \param      self        Table to release; left empty.
///
void csv_table_deinit(csv_table *self);

///
/// \brief      Read a header and records into an empty table.
///
/// \details    Each sort key is its field with whitespace trimmed from both
///             ends, including U+00A0 (no-break space) in UTF-8. Once every
///             record is read, the key kind is chosen: numbers if every
///             non-empty key is a decimal number, text otherwise.
///
///             On failure, reader->record_line is the line of the record at
///             fault.
///
/// \param      self        Table to load; must be empty.
/// \param      reader      Reader positioned at the header.
/// \param      column_name Name of the column to sort by, matched against the
///                         header's fields, trimmed.
///
/// \return     STATUS_OK; STATUS_MISSING_HEADER; STATUS_COLUMN_NOT_FOUND;
///             STATUS_FIELD_COUNT_MISMATCH; STATUS_RECORD_TOO_LONG; or any
///             status from csv_reader_next().
///
status_code csv_table_load(csv_table *self, csv_reader *reader, const char *column_name);

///
/// \brief      Sort the rows by their keys, ascending.
///
/// \details    A stable mergesort, so rows with equal keys keep their input
///             order. Rows with empty keys come first.
///
/// \param      self        Table to sort.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY; on failure, the rows are
///             unchanged.
///
status_code csv_table_sort(csv_table *self);

///
/// \brief      Write the header, then each row's raw text, one per line.
///
/// \param      self        Table to write.
/// \param      stream      Stream to write to, such as stdout.
///
/// \return     STATUS_OK or STATUS_FILE_ERROR.
///
status_code csv_table_write(const csv_table *self, FILE *stream);

/// @}

#ifdef __cplusplus
}
#endif

#endif // CSV_SORTER_CSV_TABLE_H
