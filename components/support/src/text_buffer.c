///
/// \file       text_buffer.c
/// \ingroup    support
/// \brief      Growable array of bytes.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/text_buffer.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// Smallest allocation, so short buffers don't regrow every few bytes.
#define TEXT_BUFFER_MINIMUM_CAPACITY 64

void text_buffer_init(text_buffer *const self) {
    self->data = NULL;
    self->length = 0;
    self->capacity = 0;
}

void text_buffer_deinit(text_buffer *const self) {
    free(self->data);
    text_buffer_init(self);
}

status_code text_buffer_reserve(text_buffer *const self, size_t capacity) {
    if (capacity <= self->capacity) {
        return STATUS_OK;
    }

    size_t grown = self->capacity > SIZE_MAX / 2 ? SIZE_MAX : self->capacity * 2;
    if (grown < TEXT_BUFFER_MINIMUM_CAPACITY) {
        grown = TEXT_BUFFER_MINIMUM_CAPACITY;
    }
    if (grown < capacity) {
        grown = capacity;
    }

    char *const data = realloc(self->data, grown);
    if (data == NULL) {
        return STATUS_OUT_OF_MEMORY;
    }

    self->data = data;
    self->capacity = grown;
    return STATUS_OK;
}

status_code text_buffer_append(text_buffer *const self, const char *bytes, size_t length) {
    // memcpy with a NULL source is undefined even for 0 bytes.
    if (length == 0) {
        return STATUS_OK;
    }
    if (length > SIZE_MAX - self->length) {
        return STATUS_OUT_OF_MEMORY;
    }

    const status_code status = text_buffer_reserve(self, self->length + length);
    if (status != STATUS_OK) {
        return status;
    }

    memcpy(self->data + self->length, bytes, length);
    self->length += length;
    return STATUS_OK;
}
