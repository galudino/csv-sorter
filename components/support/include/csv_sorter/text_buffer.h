///
/// \file       text_buffer.h
/// \ingroup    support
/// \brief      Growable array of bytes.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#ifndef CSV_SORTER_TEXT_BUFFER_H
#define CSV_SORTER_TEXT_BUFFER_H

#include <csv_sorter/status_code.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// \addtogroup support
/// @{

///
/// \brief      Growable array of bytes, not necessarily NUL-terminated.
///
/// \details    Capacity doubles as the buffer fills, so appending n bytes
///             one at a time costs O(n) overall. Clearing keeps the
///             capacity, so a buffer reused for every record of a file
///             stops allocating once it fits the longest one.
///
/// \par Example
///             Build a C string, from text_buffer_basics.c:
///
/// \snippet    text_buffer_basics.c building
///
typedef struct text_buffer {
    char *data;      ///< The bytes; NULL until the first allocation.
    size_t length;   ///< Number of bytes in use.
    size_t capacity; ///< Number of bytes allocated.
} text_buffer;

///
/// \brief      Initialize an empty buffer, without allocating.
///
/// \param      self        Buffer to initialize.
///
void text_buffer_init(text_buffer *self);

///
/// \brief      Release a buffer's memory.
///
/// \param      self        Buffer to release; left empty.
///
void text_buffer_deinit(text_buffer *self);

///
/// \brief      Grow a buffer to hold at least a given number of bytes.
///
/// \details    Grows to at least double the current capacity, so repeated
///             calls stay amortized O(1). Never shrinks.
///
/// \param      self        Buffer to grow.
/// \param      capacity    Number of bytes it must hold.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY; on failure, self is unchanged.
///
status_code text_buffer_reserve(text_buffer *self, size_t capacity);

///
/// \brief      Append bytes to a buffer.
///
/// \param      self        Buffer to append to.
/// \param      bytes       Bytes to append; may be NULL if length is 0.
/// \param      length      Number of bytes.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY; on failure, self is unchanged.
///
status_code text_buffer_append(text_buffer *self, const char *bytes, size_t length);

///
/// \brief      Append one byte to a buffer.
///
/// \details    Inline, since the CSV tokenizer calls it for nearly every
///             byte it reads.
///
/// \param      self        Buffer to append to.
/// \param      byte        Byte to append.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY; on failure, self is unchanged.
///
static inline status_code text_buffer_push(text_buffer *self, char byte) {
    if (self->length == self->capacity) {
        const status_code status = text_buffer_reserve(self, self->length + 1);
        if (status != STATUS_OK) {
            return status;
        }
    }

    self->data[self->length++] = byte;
    return STATUS_OK;
}

///
/// \brief      Empty a buffer, keeping its capacity.
///
/// \param      self        Buffer to empty.
///
static inline void text_buffer_clear(text_buffer *self) { self->length = 0; }

/// @}

#ifdef __cplusplus
}
#endif

#endif // CSV_SORTER_TEXT_BUFFER_H
