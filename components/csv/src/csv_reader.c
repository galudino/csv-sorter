///
/// \file       csv_reader.c
/// \ingroup    csv
/// \brief      Record-at-a-time CSV tokenizer over a file descriptor.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/csv_reader.h>

#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

///
/// \brief      What a byte did to the record being read.
///
typedef enum csv_event {
    CSV_EVENT_NONE,          ///< The record continues.
    CSV_EVENT_END_OF_RECORD, ///< A line break ended the record.
    CSV_EVENT_BLANK_LINE,    ///< A line break ended a line with no fields.
} csv_event;

csv_dialect csv_dialect_default(void) {
    return (csv_dialect){.delimiter = ',', .enclosure = '"', .escape = '\\'};
}

///
/// \brief      Check whether a character is a line break.
///
/// \param      c           Character to check.
///
/// \return     True for a line feed or a carriage return.
///
static bool is_line_break(char c) { return c == '\n' || c == '\r'; }

///
/// \brief      Check whether a character is a space or tab.
///
/// \param      c           Character to check.
///
/// \return     True for a space or a tab.
///
static inline bool is_space(char c) { return c == ' ' || c == '\t'; }

///
/// \brief      Check whether a character is a dialect's escape.
///
/// \param      dialect     Dialect.
/// \param      c           Character to check.
///
/// \return     True if the dialect has an escape and c is it.
///
static inline bool is_escape(const csv_dialect *dialect, char c) {
    return dialect->escape != '\0' && c == dialect->escape;
}

///
/// \brief      Check that a dialect's structural characters can be told apart.
///
/// \param      dialect     Dialect to check.
///
/// \return     True if the dialect is usable.
///
static bool dialect_is_valid(csv_dialect dialect) {
    if (dialect.delimiter == '\0' || dialect.enclosure == '\0') {
        return false;
    }
    if (is_line_break(dialect.delimiter) || is_line_break(dialect.enclosure) ||
        is_line_break(dialect.escape)) {
        return false;
    }
    if (dialect.delimiter == dialect.enclosure) {
        return false;
    }

    // An escape equal to the enclosure would also escape the closing
    // enclosure, so no enclosure could ever close. RFC 4180's doubled
    // enclosure ("") already covers that case.
    return dialect.escape != dialect.delimiter && dialect.escape != dialect.enclosure;
}

status_code csv_reader_init(csv_reader *const self, int fd, csv_dialect dialect,
                            size_t chunk_size) {
    *self = (csv_reader){.fd = fd, .dialect = dialect, .state = CSV_STATE_FIELD_START};
    text_buffer_init(&self->record);
    text_buffer_init(&self->fields);

    if (fd < 0 || !dialect_is_valid(dialect) || chunk_size == 0 ||
        chunk_size > CSV_READER_MAXIMUM_CHUNK_SIZE) {
        return STATUS_INVALID_ARGUMENT;
    }

    self->chunk = malloc(chunk_size);
    if (self->chunk == NULL) {
        return STATUS_OUT_OF_MEMORY;
    }

    self->chunk_size = chunk_size;
    return STATUS_OK;
}

void csv_reader_deinit(csv_reader *const self) {
    free(self->chunk);
    free(self->field_offsets);
    text_buffer_deinit(&self->record);
    text_buffer_deinit(&self->fields);

    *self = (csv_reader){.fd = -1};
}

///
/// \brief      Read the next chunk.
///
/// \details    Retries a read(2) interrupted by a signal. Sets end_of_input
///             when read(2) returns 0.
///
/// \param      self        Reader.
///
/// \return     STATUS_OK or STATUS_FILE_ERROR.
///
static status_code csv_reader_fill(csv_reader *const self) {
    ssize_t count = 0;
    do {
        count = read(self->fd, self->chunk, self->chunk_size);
    } while (count < 0 && errno == EINTR);

    if (count < 0) {
        return STATUS_FILE_ERROR;
    }

    self->chunk_length = (size_t)count;
    self->chunk_position = 0;
    self->end_of_input = count == 0;
    return STATUS_OK;
}

///
/// \brief      Append a character to the field being read.
///
/// \param      self        Reader.
/// \param      c           Character to append.
/// \param      keep        False for unenclosed whitespace, which is trimmed
///                         if nothing but whitespace follows it.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY.
///
static inline status_code csv_reader_push(csv_reader *const self, char c, bool keep) {
    const status_code status = text_buffer_push(&self->fields, c);
    if (status == STATUS_OK && keep) {
        self->field_keep = self->fields.length;
    }
    return status;
}

///
/// \brief      End the field being read.
///
/// \details    Trims its trailing unenclosed whitespace, NUL-terminates it,
///             and records where it starts.
///
/// \param      self        Reader.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY.
///
static status_code csv_reader_end_field(csv_reader *const self) {
    if (self->field_count == self->field_capacity) {
        const size_t capacity = self->field_capacity == 0 ? 16 : self->field_capacity * 2;
        size_t *const offsets = realloc(self->field_offsets, capacity * sizeof *offsets);
        if (offsets == NULL) {
            return STATUS_OUT_OF_MEMORY;
        }

        self->field_offsets = offsets;
        self->field_capacity = capacity;
    }

    self->fields.length = self->field_keep;
    const status_code status = text_buffer_push(&self->fields, '\0');
    if (status != STATUS_OK) {
        return status;
    }

    self->field_offsets[self->field_count++] = self->field_start;
    self->field_start = self->fields.length;
    self->field_keep = self->fields.length;
    return STATUS_OK;
}

///
/// \brief      Handle a character before a field's first character.
///
/// \param      self        Reader.
/// \param      c           Character read.
/// \param      event       Receives what the character did to the record.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY.
///
static inline status_code csv_reader_step_field_start(csv_reader *const self, char c,
                                                      csv_event *event) {
    const csv_dialect *const dialect = &self->dialect;

    if (c == dialect->delimiter) {
        return csv_reader_end_field(self);
    }
    if (c == '\n') {
        if (self->field_count == 0) {
            *event = CSV_EVENT_BLANK_LINE;
            return STATUS_OK;
        }
        *event = CSV_EVENT_END_OF_RECORD;
        return csv_reader_end_field(self);
    }
    if (c == '\r' || is_space(c)) {
        return STATUS_OK;
    }
    if (c == dialect->enclosure) {
        self->state = CSV_STATE_ENCLOSURE;
        return STATUS_OK;
    }
    if (is_escape(dialect, c)) {
        self->state = CSV_STATE_FIELD_ESCAPE;
        return STATUS_OK;
    }

    self->state = CSV_STATE_FIELD;
    return csv_reader_push(self, c, true);
}

///
/// \brief      Handle a character in a field without an enclosure.
///
/// \details    Also handles a character after a closing enclosure that
///             neither doubles it nor ends the field: from there on, the
///             field continues without an enclosure.
///
/// \param      self        Reader.
/// \param      c           Character read.
/// \param      event       Receives what the character did to the record.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY.
///
static inline status_code csv_reader_step_field(csv_reader *const self, char c, csv_event *event) {
    const csv_dialect *const dialect = &self->dialect;

    if (c == dialect->delimiter) {
        self->state = CSV_STATE_FIELD_START;
        return csv_reader_end_field(self);
    }
    if (c == '\n') {
        *event = CSV_EVENT_END_OF_RECORD;
        return csv_reader_end_field(self);
    }
    if (c == '\r') {
        return STATUS_OK;
    }
    if (is_escape(dialect, c)) {
        self->state = CSV_STATE_FIELD_ESCAPE;
        return STATUS_OK;
    }

    // An enclosure character after the start of a field is literal.
    self->state = CSV_STATE_FIELD;
    return csv_reader_push(self, c, !is_space(c));
}

///
/// \brief      Run one character through the state machine.
///
/// \details    Each state compares the delimiter first, so a tab or space
///             delimiter is not taken for whitespace.
///
/// \param      self        Reader.
/// \param      c           Character read.
/// \param      event       Receives what the character did to the record.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY.
///
static inline status_code csv_reader_step(csv_reader *const self, char c, csv_event *event) {
    *event = CSV_EVENT_NONE;

    switch (self->state) {
    case CSV_STATE_FIELD_START:
        return csv_reader_step_field_start(self, c, event);

    case CSV_STATE_FIELD:
        return csv_reader_step_field(self, c, event);

    case CSV_STATE_FIELD_ESCAPE:
        self->state = CSV_STATE_FIELD;
        return csv_reader_push(self, c, true);

    case CSV_STATE_ENCLOSURE:
        if (c == self->dialect.enclosure) {
            self->state = CSV_STATE_ENCLOSURE_END;
            return STATUS_OK;
        }
        if (is_escape(&self->dialect, c)) {
            self->state = CSV_STATE_ENCLOSURE_ESCAPE;
            return STATUS_OK;
        }
        return csv_reader_push(self, c, true);

    case CSV_STATE_ENCLOSURE_ESCAPE:
        self->state = CSV_STATE_ENCLOSURE;
        return csv_reader_push(self, c, true);

    case CSV_STATE_ENCLOSURE_END:
        if (c == self->dialect.enclosure) {
            // A doubled enclosure stands for one literal enclosure.
            self->state = CSV_STATE_ENCLOSURE;
            return csv_reader_push(self, c, true);
        }
        // Anything else ends the enclosure: what follows it, if not the
        // end of the field, joins the field.
        return csv_reader_step_field(self, c, event);
    }

    return STATUS_OK;
}

///
/// \brief      Start reading a new record.
///
/// \param      self        Reader.
///
static void csv_reader_reset_record(csv_reader *const self) {
    text_buffer_clear(&self->record);
    text_buffer_clear(&self->fields);
    self->field_start = 0;
    self->field_keep = 0;
    self->field_count = 0;
    self->state = CSV_STATE_FIELD_START;
    self->record_line = self->line_count + 1;
}

///
/// \brief      Finish the raw text of a record.
///
/// \details    Drops a trailing carriage return, from a CRLF line break, and
///             NUL-terminates the text.
///
/// \param      self        Reader.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY.
///
static status_code csv_reader_end_record(csv_reader *const self) {
    text_buffer *const record = &self->record;
    if (record->length > 0 && record->data[record->length - 1] == '\r') {
        --record->length;
    }

    const status_code status = text_buffer_push(record, '\0');
    if (status == STATUS_OK) {
        --record->length;
    }
    return status;
}

///
/// \brief      Finish the record in progress at the end of the input.
///
/// \param      self        Reader.
/// \param      has_record  Receives true if the input ended inside a record.
///
/// \return     STATUS_OK, STATUS_PARSE_ERROR, or STATUS_OUT_OF_MEMORY.
///
static status_code csv_reader_end_input(csv_reader *const self, bool *has_record) {
    status_code status = STATUS_OK;

    switch (self->state) {
    case CSV_STATE_ENCLOSURE:
    case CSV_STATE_ENCLOSURE_ESCAPE:
        return STATUS_PARSE_ERROR;

    case CSV_STATE_FIELD_START:
        if (self->field_count == 0) {
            // Nothing but whitespace since the last record.
            return STATUS_OK;
        }
        break;

    case CSV_STATE_FIELD_ESCAPE:
        // An escape with nothing after it is taken literally.
        status = csv_reader_push(self, self->dialect.escape, true);
        break;

    case CSV_STATE_FIELD:
    case CSV_STATE_ENCLOSURE_END:
        break;
    }

    if (status == STATUS_OK) {
        status = csv_reader_end_field(self);
    }
    if (status == STATUS_OK) {
        status = csv_reader_end_record(self);
    }

    *has_record = status == STATUS_OK;
    return status;
}

status_code csv_reader_next(csv_reader *const self, bool *has_record) {
    *has_record = false;
    csv_reader_reset_record(self);

    if (self->end_of_input) {
        return STATUS_OK;
    }

    // The record's raw text is copied a span at a time: from span_start to
    // the line break, or to the end of the chunk before it is overwritten.
    size_t span_start = self->chunk_position;

    for (;;) {
        if (self->chunk_position == self->chunk_length) {
            status_code status = text_buffer_append(&self->record, self->chunk + span_start,
                                                    self->chunk_position - span_start);
            if (status == STATUS_OK) {
                status = csv_reader_fill(self);
            }
            if (status != STATUS_OK) {
                return status;
            }
            if (self->end_of_input) {
                return csv_reader_end_input(self, has_record);
            }
            span_start = 0;
        }

        const char c = self->chunk[self->chunk_position++];
        csv_event event = CSV_EVENT_NONE;
        status_code status = csv_reader_step(self, c, &event);
        if (status != STATUS_OK) {
            return status;
        }

        if (c == '\n') {
            ++self->line_count;
        }

        if (event == CSV_EVENT_END_OF_RECORD) {
            // The span ends before the line break.
            status = text_buffer_append(&self->record, self->chunk + span_start,
                                        self->chunk_position - 1 - span_start);
            if (status == STATUS_OK) {
                status = csv_reader_end_record(self);
            }

            *has_record = status == STATUS_OK;
            return status;
        }

        if (event == CSV_EVENT_BLANK_LINE) {
            csv_reader_reset_record(self);
            span_start = self->chunk_position;
        }
    }
}

csv_text csv_reader_field(const csv_reader *const self, size_t index) {
    const size_t start = self->field_offsets[index];
    const size_t end =
        index + 1 < self->field_count ? self->field_offsets[index + 1] : self->fields.length;

    // Each field ends with a NUL terminator, which the length leaves out.
    return (csv_text){.text = self->fields.data + start, .length = end - start - 1};
}

csv_text csv_reader_record(const csv_reader *const self) {
    // An empty record never reaches the caller, so data is not NULL here.
    return (csv_text){.text = self->record.data, .length = self->record.length};
}
