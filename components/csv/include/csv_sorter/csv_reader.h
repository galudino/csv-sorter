///
/// \file       csv_reader.h
/// \ingroup    csv
/// \brief      Record-at-a-time CSV tokenizer over a file descriptor.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#ifndef CSV_SORTER_CSV_READER_H
#define CSV_SORTER_CSV_READER_H

#include <csv_sorter/status_code.h>
#include <csv_sorter/text_buffer.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// \addtogroup csv
/// @{

/// Bytes per read(2) when the caller has no reason to pick another size.
#define CSV_READER_DEFAULT_CHUNK_SIZE 65536U

/// Largest chunk size csv_reader_init() accepts.
#define CSV_READER_MAXIMUM_CHUNK_SIZE 1073741824U

///
/// \brief      The characters that give a CSV its structure.
///
/// \details    csv_dialect_default() gives ',', '"', and '\\'. csv_reader_init()
///             rejects a dialect whose characters it can't tell apart.
///
/// \par Example
///             Semicolons, single quotes, and no escape, from custom_dialect.c:
///
/// \snippet    custom_dialect.c dialect
///
typedef struct csv_dialect {
    char delimiter; ///< Separates fields; ',' by default.
    char enclosure; ///< Encloses a field that holds delimiters or line breaks; '"' by default.
    char escape;    ///< Makes the next character literal; '\\' by default, or '\0' for none.
} csv_dialect;

///
/// \brief      The default dialect: ',' delimits, '"' encloses, '\\' escapes.
///
/// \return     The default dialect.
///
csv_dialect csv_dialect_default(void);

///
/// \brief      Where the tokenizer is within a record.
///
/// \details    Internal to the reader; it lives in csv_reader so that a
///             field can span any number of chunks.
///
typedef enum csv_state {
    CSV_STATE_FIELD_START,      ///< Before a field's first character; skipping whitespace.
    CSV_STATE_FIELD,            ///< In a field without an enclosure.
    CSV_STATE_FIELD_ESCAPE,     ///< In a field without an enclosure, after an escape.
    CSV_STATE_ENCLOSURE,        ///< In an enclosure.
    CSV_STATE_ENCLOSURE_ESCAPE, ///< In an enclosure, after an escape.
    CSV_STATE_ENCLOSURE_END,    ///< After an enclosure character that closes the enclosure,
                                ///< unless another one follows it.
} csv_state;

///
/// \brief      A view of a field or a record, owned by the reader.
///
/// \details    Valid until the next call to csv_reader_next() or
///             csv_reader_deinit(). The text is NUL-terminated.
///
typedef struct csv_text {
    const char *text; ///< The text.
    size_t length;    ///< Its length, not counting the NUL terminator.
} csv_text;

///
/// \brief      Reads a CSV one record at a time.
///
/// \details    Reads chunk_size bytes at a time with read(2), and runs each
///             byte through a finite-state machine. The state carries over
///             from one chunk to the next, so fields and records may span
///             chunks; memory use is the chunk plus the longest record.
///
///             Fields follow RFC 4180, with these extensions:
///             - An escape character makes the next character literal, in
///               or out of an enclosure.
///             - Spaces and tabs outside an enclosure are trimmed from the
///               ends of a field. Inside one, they are kept.
///             - Text after a closing enclosure joins the field: "ab"cd
///               reads as abcd.
///             - Carriage returns outside an enclosure are dropped, so CRLF
///               line breaks read the same as LF.
///             - Lines that are empty or hold only whitespace are skipped.
///
///             @ref tokenizer explains the state machine.
///
/// \par Example
///             Read a file one record at a time, from read_records.c:
///
/// \snippet    read_records.c reading
///
/// \see        csv_dialect, csv_table_load()
///
typedef struct csv_reader {
    int fd;              ///< File descriptor to read from; not owned.
    csv_dialect dialect; ///< Structural characters.

    char *chunk;           ///< Bytes from the most recent read(2).
    size_t chunk_size;     ///< Capacity of chunk.
    size_t chunk_length;   ///< Number of bytes in chunk.
    size_t chunk_position; ///< Index of the next unread byte in chunk.
    bool end_of_input;     ///< True once read(2) has returned 0.

    csv_state state;    ///< Tokenizer state.
    text_buffer record; ///< Raw text of the current record, without its line break.
    text_buffer fields; ///< The current record's field values, each NUL-terminated.
    size_t field_start; ///< Offset in fields of the field being read.
    size_t field_keep;  ///< Length of fields once trailing unenclosed whitespace is trimmed.

    size_t *field_offsets; ///< Offset in fields of each field; field_count entries.
    size_t field_count;    ///< Number of fields in the current record.
    size_t field_capacity; ///< Number of entries allocated in field_offsets.
    size_t line_count;     ///< Number of line breaks read so far.
    size_t record_line;    ///< Line on which the current record starts, from 1.
} csv_reader;

///
/// \brief      Initialize a reader.
///
/// \details    On failure, self is left empty and safe to pass to
///             csv_reader_deinit().
///
/// \param      self        Reader to initialize.
/// \param      fd          File descriptor to read from, such as STDIN_FILENO.
///                         The caller keeps ownership.
/// \param      dialect     Structural characters. The delimiter and enclosure
///                         must differ from each other, from the escape, and
///                         from line breaks.
/// \param      chunk_size  Bytes per read(2), from 1 to CSV_READER_MAXIMUM_CHUNK_SIZE.
///
/// \return     STATUS_OK, STATUS_INVALID_ARGUMENT, or STATUS_OUT_OF_MEMORY.
///
status_code csv_reader_init(csv_reader *self, int fd, csv_dialect dialect, size_t chunk_size);

///
/// \brief      Release a reader's memory. Does not close its file descriptor.
///
/// \param      self        Reader to release; left empty.
///
void csv_reader_deinit(csv_reader *self);

///
/// \brief      Read the next record.
///
/// \details    On success, field_count holds the number of fields, and
///             csv_reader_field() and csv_reader_record() return them.
///
/// \param      self        Reader.
/// \param      has_record  Receives true if a record was read, or false at
///                         the end of the input.
///
/// \return     STATUS_OK; STATUS_PARSE_ERROR if the input ends inside an
///             enclosure; STATUS_FILE_ERROR if read(2) fails; or
///             STATUS_OUT_OF_MEMORY.
///
status_code csv_reader_next(csv_reader *self, bool *has_record);

///
/// \brief      Get one field of the current record.
///
/// \details    Enclosures and escapes are removed, and unenclosed
///             whitespace is trimmed from the ends.
///
/// \param      self        Reader.
/// \param      index       Field index, less than field_count.
///
/// \return     The field's value.
///
csv_text csv_reader_field(const csv_reader *self, size_t index);

///
/// \brief      Get the raw text of the current record.
///
/// \details    The record exactly as read, without the line break that ends
///             it. A record whose enclosures hold line breaks spans several
///             lines.
///
/// \param      self        Reader.
///
/// \return     The record's text.
///
csv_text csv_reader_record(const csv_reader *self);

/// @}

#ifdef __cplusplus
}
#endif

#endif // CSV_SORTER_CSV_READER_H
