///
/// \file       read_records.c
/// \brief      Example: print every field of every record in a CSV file.
///
/// \details    Opens a file with open(2), hands its descriptor to a
///             csv_reader, and prints each record's line number and fields.
///             A small chunk size, given on the command line, shows that
///             records come out the same however the file is split up.
///
///             Usage: read_records <file.csv> [chunk_size]
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/csv_reader.h>
#include <csv_sorter/status_code.h>

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

///
/// \brief      Example entry point.
///
/// \param      argc        Number of command-line arguments.
/// \param      argv        Command-line arguments: a CSV path and an
///                         optional chunk size.
///
/// \return     EXIT_SUCCESS if every record was read; EXIT_FAILURE otherwise.
///
int main(int argc, const char *argv[]) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s <file.csv> [chunk_size]\n", argv[0]);
        return EXIT_FAILURE;
    }

    const size_t chunk_size =
        argc == 3 ? strtoul(argv[2], NULL, 10) : CSV_READER_DEFAULT_CHUNK_SIZE;

    const int fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }

    // [reading]
    csv_reader reader;
    status_code status = csv_reader_init(&reader, fd, csv_dialect_default(), chunk_size);

    bool has_record = false;
    while (status == STATUS_OK && (status = csv_reader_next(&reader, &has_record)) == STATUS_OK &&
           has_record) {
        printf("line %zu, %zu fields:", reader.record_line, reader.field_count);

        for (size_t i = 0; i < reader.field_count; ++i) {
            const csv_text field = csv_reader_field(&reader, i);
            printf(" [%s]", field.text);
        }
        printf("\n");
    }
    // [reading]

    if (status != STATUS_OK) {
        fprintf(stderr, "%s, line %zu: %s.\n", argv[1], reader.record_line,
                status_code_string(status));
    }

    csv_reader_deinit(&reader);
    close(fd);
    return status == STATUS_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
