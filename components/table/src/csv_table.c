///
/// \file       csv_table.c
/// \ingroup    table
/// \brief      A CSV held in memory, sortable by one column.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/csv_table.h>
#include <csv_sorter/mergesort.h>

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

void csv_table_init(csv_table *const self) {
    *self = (csv_table){.key_kind = CSV_KEY_TEXT};
    text_buffer_init(&self->text);
}

void csv_table_deinit(csv_table *const self) {
    text_buffer_deinit(&self->text);
    free(self->rows);
    csv_table_init(self);
}

///
/// \brief      Measure the whitespace at the start of some text.
///
/// \details    Counts ASCII whitespace and U+00A0 (no-break space) in UTF-8,
///             0xC2 0xA0, which the IMDB data set leaves after its titles.
///
/// \param      text        Text to measure.
/// \param      length      Its length.
///
/// \return     Number of leading whitespace bytes.
///
static size_t leading_space(const char *text, size_t length) {
    size_t i = 0;
    for (;;) {
        if (i < length && isspace((unsigned char)text[i])) {
            i += 1;
        } else if (i + 1 < length && (unsigned char)text[i] == 0xC2 &&
                   (unsigned char)text[i + 1] == 0xA0) {
            i += 2;
        } else {
            return i;
        }
    }
}

///
/// \brief      Measure the whitespace at the end of some text.
///
/// \param      text        Text to measure.
/// \param      length      Its length.
///
/// \return     Number of trailing whitespace bytes, counted as in leading_space().
///
static size_t trailing_space(const char *text, size_t length) {
    size_t n = length;
    for (;;) {
        if (n > 0 && isspace((unsigned char)text[n - 1])) {
            n -= 1;
        } else if (n > 1 && (unsigned char)text[n - 2] == 0xC2 &&
                   (unsigned char)text[n - 1] == 0xA0) {
            n -= 2;
        } else {
            return length - n;
        }
    }
}

///
/// \brief      Trim whitespace from both ends of some text.
///
/// \param      field       Text to trim.
///
/// \return     The trimmed text. It is not NUL-terminated unless field was
///             and had no trailing whitespace.
///
static csv_text trim(csv_text field) {
    const size_t start = leading_space(field.text, field.length);
    const size_t end = field.length - trailing_space(field.text + start, field.length - start);
    return (csv_text){.text = field.text + start, .length = end - start};
}

///
/// \brief      Parse a whole string as a decimal number.
///
/// \details    Accepts what strtod() does in the C locale, except for
///             infinities, NaNs, and hexadecimal: an optional sign, then a
///             digit or a decimal point and digit.
///
/// \param      text        NUL-terminated text to parse.
/// \param      value       Receives the value.
///
/// \return     True if text is entirely a decimal number.
///
static bool parse_number(const char *text, double *value) {
    const char *digits = text;
    if (*digits == '+' || *digits == '-') {
        ++digits;
    }

    const bool starts_with_digit = isdigit((unsigned char)digits[0]) ||
                                   (digits[0] == '.' && isdigit((unsigned char)digits[1]));
    if (!starts_with_digit || strpbrk(digits, "xX") != NULL) {
        return false;
    }

    char *end = NULL;
    const double parsed = strtod(text, &end);
    if (*end != '\0' || isnan(parsed)) {
        return false;
    }

    // Out-of-range values come back as ±HUGE_VAL or 0, which still sort
    // where they belong.
    *value = parsed;
    return true;
}

///
/// \brief      Pack a key's first bytes into an integer that sorts as strcmp() does.
///
/// \param      key         Key text.
/// \param      length      Its length.
///
/// \return     Up to 8 bytes, big-endian and zero-padded.
///
static uint64_t key_prefix(const char *key, size_t length) {
    uint64_t prefix = 0;
    for (size_t i = 0; i < sizeof prefix; ++i) {
        prefix <<= 8;
        if (i < length) {
            prefix |= (unsigned char)key[i];
        }
    }
    return prefix;
}

///
/// \brief      Find the column to sort by.
///
/// \param      reader      Reader holding the header.
/// \param      column_name Column to find.
/// \param      index       Receives its index.
///
/// \return     True if some header field, trimmed, matches column_name.
///
static bool find_column(const csv_reader *reader, const char *column_name, size_t *index) {
    const size_t name_length = strlen(column_name);

    for (size_t i = 0; i < reader->field_count; ++i) {
        const csv_text name = trim(csv_reader_field(reader, i));
        if (name.length == name_length && memcmp(name.text, column_name, name_length) == 0) {
            *index = i;
            return true;
        }
    }

    return false;
}

///
/// \brief      Append a row for the reader's current record.
///
/// \details    Copies the record's raw text and its sort key into the
///             table's text. The key is NUL-terminated, for strtod() and
///             strcmp().
///
/// \param      self        Table.
/// \param      reader      Reader holding the record.
///
/// \return     STATUS_OK, STATUS_RECORD_TOO_LONG, or STATUS_OUT_OF_MEMORY.
///
static status_code csv_table_append(csv_table *const self, const csv_reader *reader) {
    const csv_text record = csv_reader_record(reader);
    const csv_text key = trim(csv_reader_field(reader, self->sort_column));

    // Lengths fit in 32 bits, and in the int that printf's "%.*s" takes.
    if (record.length > INT_MAX) {
        return STATUS_RECORD_TOO_LONG;
    }

    if (self->row_count == self->row_capacity) {
        const size_t capacity = self->row_capacity == 0 ? 256 : self->row_capacity * 2;
        csv_row *const rows = realloc(self->rows, capacity * sizeof *rows);
        if (rows == NULL) {
            return STATUS_OUT_OF_MEMORY;
        }

        self->rows = rows;
        self->row_capacity = capacity;
    }

    const size_t record_offset = self->text.length;
    status_code status = text_buffer_append(&self->text, record.text, record.length);

    const size_t key_offset = self->text.length;
    if (status == STATUS_OK) {
        status = text_buffer_append(&self->text, key.text, key.length);
    }
    if (status == STATUS_OK) {
        status = text_buffer_push(&self->text, '\0');
    }
    if (status != STATUS_OK) {
        return status;
    }

    // strcmp() stops at a NUL, so a key ends at its first one.
    self->rows[self->row_count++] = (csv_row){
        .record_offset = record_offset,
        .key_offset = key_offset,
        .record_length = (uint32_t)record.length,
        .key_length = (uint32_t)strnlen(key.text, key.length),
    };
    return STATUS_OK;
}

///
/// \brief      Choose how keys compare, and fill in each row's key.
///
/// \details    Numbers if every non-empty key parses as one; text otherwise.
///
/// \param      self        Table.
///
static void csv_table_prepare_keys(csv_table *const self) {
    self->key_kind = CSV_KEY_NUMBER;

    for (size_t i = 0; i < self->row_count; ++i) {
        csv_row *const row = &self->rows[i];
        if (row->key_length > 0 &&
            !parse_number(self->text.data + row->key_offset, &row->key.number)) {
            self->key_kind = CSV_KEY_TEXT;
            break;
        }
    }

    if (self->key_kind == CSV_KEY_TEXT) {
        for (size_t i = 0; i < self->row_count; ++i) {
            csv_row *const row = &self->rows[i];
            row->key.prefix = key_prefix(self->text.data + row->key_offset, row->key_length);
        }
    }
}

status_code csv_table_load(csv_table *const self, csv_reader *const reader,
                           const char *column_name) {
    bool has_record = false;
    status_code status = csv_reader_next(reader, &has_record);
    if (status != STATUS_OK) {
        return status;
    }
    if (!has_record) {
        return STATUS_MISSING_HEADER;
    }

    if (!find_column(reader, column_name, &self->sort_column)) {
        return STATUS_COLUMN_NOT_FOUND;
    }

    const csv_text header = csv_reader_record(reader);
    if (header.length > INT_MAX) {
        return STATUS_RECORD_TOO_LONG;
    }

    status = text_buffer_append(&self->text, header.text, header.length);
    if (status != STATUS_OK) {
        return status;
    }

    self->header_length = header.length;
    self->column_count = reader->field_count;

    for (;;) {
        status = csv_reader_next(reader, &has_record);
        if (status != STATUS_OK || !has_record) {
            break;
        }

        if (reader->field_count != self->column_count) {
            return STATUS_FIELD_COUNT_MISMATCH;
        }

        status = csv_table_append(self, reader);
        if (status != STATUS_OK) {
            return status;
        }
    }

    if (status == STATUS_OK) {
        csv_table_prepare_keys(self);
    }
    return status;
}

status_code csv_table_sort(csv_table *const self) {
    return csv_rows_mergesort(self->rows, self->row_count, self->text.data, self->key_kind);
}

status_code csv_table_write(const csv_table *const self, FILE *stream) {
    if (fprintf(stream, "%.*s\n", (int)self->header_length, self->text.data) < 0) {
        return STATUS_FILE_ERROR;
    }

    for (size_t i = 0; i < self->row_count; ++i) {
        const csv_row *const row = &self->rows[i];
        if (fprintf(stream, "%.*s\n", (int)row->record_length,
                    self->text.data + row->record_offset) < 0) {
            return STATUS_FILE_ERROR;
        }
    }

    return fflush(stream) == 0 ? STATUS_OK : STATUS_FILE_ERROR;
}
