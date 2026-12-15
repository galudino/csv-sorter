///
/// \file       custom_dialect.c
/// \brief      Example: read a semicolon-separated file with single quotes.
///
/// \details    Many European spreadsheets write ';' between fields, since
///             ',' is their decimal separator. This example reads such text
///             through a pipe, which shows that a csv_reader takes any file
///             descriptor: a file, standard input, a pipe, or a socket.
///
///             Its dialect also turns the escape off, so the backslashes in
///             a Windows path are read as they are.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/csv_reader.h>
#include <csv_sorter/status_code.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/// Semicolon-separated text, with single-quoted fields and a Windows path.
static const char input[] = "name;price;path\n"
                            "'Brie; aged';12,50;C:\\cheese\\brie.txt\n"
                            "Gouda;'9,75';C:\\cheese\\gouda.txt\n";

///
/// \brief      Example entry point.
///
/// \return     EXIT_SUCCESS if every record was read; EXIT_FAILURE otherwise.
///
int main(void) {
    int pipe_fds[2];
    if (pipe(pipe_fds) != 0) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    // The input fits in a pipe's buffer, so one write(2) can't block.
    const ssize_t written = write(pipe_fds[1], input, strlen(input));
    close(pipe_fds[1]);
    if (written < 0 || (size_t)written != strlen(input)) {
        perror("write");
        close(pipe_fds[0]);
        return EXIT_FAILURE;
    }

    // [dialect]
    const csv_dialect dialect = {.delimiter = ';', .enclosure = '\'', .escape = '\0'};

    csv_reader reader;
    status_code status = csv_reader_init(&reader, pipe_fds[0], dialect, 16);
    // [dialect]

    bool has_record = false;
    while (status == STATUS_OK && (status = csv_reader_next(&reader, &has_record)) == STATUS_OK &&
           has_record) {
        for (size_t i = 0; i < reader.field_count; ++i) {
            printf("%s%s", i == 0 ? "" : " | ", csv_reader_field(&reader, i).text);
        }
        printf("\n");
    }

    if (status != STATUS_OK) {
        fprintf(stderr, "Could not read: %s.\n", status_code_string(status));
    }

    csv_reader_deinit(&reader);
    close(pipe_fds[0]);
    return status == STATUS_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
