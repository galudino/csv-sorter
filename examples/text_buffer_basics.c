///
/// \file       text_buffer_basics.c
/// \brief      Example: build a string in a text_buffer.
///
/// \details    A text_buffer grows as bytes are appended and keeps its
///             capacity when cleared, which is how the reader reuses one
///             buffer for every record. It isn't NUL-terminated unless you
///             push the terminator yourself.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/status_code.h>
#include <csv_sorter/text_buffer.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

///
/// \brief      Example entry point.
///
/// \return     EXIT_SUCCESS, or EXIT_FAILURE if out of memory.
///
int main(void) {
    // [building]
    text_buffer buffer;
    text_buffer_init(&buffer); // Empty; nothing allocated yet.

    const char *const words[] = {"celery", "pie", "soup"};
    status_code status = STATUS_OK;

    for (size_t i = 0; i < sizeof words / sizeof words[0] && status == STATUS_OK; ++i) {
        if (i > 0) {
            status = text_buffer_push(&buffer, ',');
        }
        if (status == STATUS_OK) {
            status = text_buffer_append(&buffer, words[i], strlen(words[i]));
        }
    }

    // Terminate it to use it as a C string.
    if (status == STATUS_OK) {
        status = text_buffer_push(&buffer, '\0');
    }
    // [building]

    if (status == STATUS_OK) {
        printf("\"%s\": length %zu, capacity %zu\n", buffer.data, buffer.length - 1,
               buffer.capacity);

        text_buffer_clear(&buffer); // Length 0, capacity kept.
        printf("cleared: length %zu, capacity %zu\n", buffer.length, buffer.capacity);
    } else {
        fprintf(stderr, "%s\n", status_code_string(status));
    }

    text_buffer_deinit(&buffer);
    return status == STATUS_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
