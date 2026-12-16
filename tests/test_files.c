///
/// \file       test_files.c
/// \brief      Temporary files for feeding the reader and capturing output.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include "test_files.h"

#include "test_harness.h"

#include <stdio.h>

void temporary_file_init(temporary_file *self, const char *contents, size_t length) {
    self->stream = tmpfile();
    REQUIRE(self->stream != NULL);

    // fwrite() must not get a null pointer, even for zero bytes.
    if (length > 0) {
        REQUIRE(fwrite(contents, 1, length, self->stream) == length);
    }
    REQUIRE(fflush(self->stream) == 0);
    REQUIRE(fseek(self->stream, 0, SEEK_SET) == 0);
}

void temporary_file_deinit(temporary_file *self) {
    if (self->stream != NULL) {
        (void)fclose(self->stream);
        self->stream = NULL;
    }
}

int temporary_file_descriptor(const temporary_file *self) { return fileno(self->stream); }

void temporary_file_contents(const temporary_file *self, text_buffer *contents) {
    REQUIRE(fflush(self->stream) == 0);
    REQUIRE(fseek(self->stream, 0, SEEK_SET) == 0);

    text_buffer_clear(contents);

    char buffer[4096];
    size_t count = 0;
    while ((count = fread(buffer, 1, sizeof(buffer), self->stream)) > 0) {
        REQUIRE(text_buffer_append(contents, buffer, count) == STATUS_OK);
    }
}
