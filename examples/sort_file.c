///
/// \file       sort_file.c
/// \brief      Example: sort a CSV file into a new file, as Project 1 names it.
///
/// \details    Sorts <name>.csv by a column and writes
///             <name>-sorted-<column>.csv next to it: the naming Project 1
///             (the multiprocess sorter) uses. An optional third argument
///             names the output file instead. Shows the whole csv_table API,
///             and how to report a load error with the line at fault.
///
///             Usage: sort_file <file.csv> <column> [output.csv]
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/csv_reader.h>
#include <csv_sorter/csv_table.h>
#include <csv_sorter/status_code.h>

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

///
/// \brief      Build the output path: input.csv becomes input-sorted-<column>.csv.
///
/// \param      input       Input path.
/// \param      column      Column the file is sorted by.
///
/// \return     A newly allocated path for the caller to free, or NULL if out
///             of memory.
///
static char *sorted_path(const char *input, const char *column) {
    size_t stem = strlen(input);
    if (stem >= 4 && strcmp(input + stem - 4, ".csv") == 0) {
        stem -= 4;
    }

    const size_t length = stem + strlen("-sorted-") + strlen(column) + strlen(".csv");
    char *const path = malloc(length + 1);
    if (path != NULL) {
        snprintf(path, length + 1, "%.*s-sorted-%s.csv", (int)stem, input, column);
    }
    return path;
}

///
/// \brief      Load, sort, and write one file.
///
/// \param      input       Path of the CSV to sort.
/// \param      column      Column to sort by.
/// \param      output_path Path to write, or NULL for <name>-sorted-<column>.csv
///                         next to the input.
///
/// \return     STATUS_OK, or the first failure, already reported on stderr.
///
static status_code sort_file(const char *input, const char *column, const char *output_path) {
    const int fd = open(input, O_RDONLY);
    if (fd < 0) {
        perror(input);
        return STATUS_FILE_ERROR;
    }

    // [sorting]
    csv_reader reader;
    csv_table table;
    csv_table_init(&table);

    status_code status =
        csv_reader_init(&reader, fd, csv_dialect_default(), CSV_READER_DEFAULT_CHUNK_SIZE);
    if (status == STATUS_OK) {
        status = csv_table_load(&table, &reader, column);
        if (status != STATUS_OK) {
            fprintf(stderr, "%s, line %zu: %s.\n", input, reader.record_line,
                    status_code_string(status));
        }
    }
    if (status == STATUS_OK) {
        status = csv_table_sort(&table);
    }
    // [sorting]

    char *const default_output =
        status == STATUS_OK && output_path == NULL ? sorted_path(input, column) : NULL;
    const char *const output = output_path != NULL ? output_path : default_output;
    if (status == STATUS_OK && output == NULL) {
        status = STATUS_OUT_OF_MEMORY;
    }

    if (status == STATUS_OK) {
        FILE *const stream = fopen(output, "w");
        status = stream != NULL ? csv_table_write(&table, stream) : STATUS_FILE_ERROR;
        if (stream != NULL && fclose(stream) != 0) {
            status = STATUS_FILE_ERROR;
        }

        if (status == STATUS_OK) {
            printf("Sorted %zu records by %s (%s): %s\n", table.row_count, column,
                   table.key_kind == CSV_KEY_NUMBER ? "numbers" : "text", output);
        } else {
            fprintf(stderr, "Could not write %s.\n", output);
        }
    }

    free(default_output);
    csv_table_deinit(&table);
    csv_reader_deinit(&reader);
    close(fd);
    return status;
}

///
/// \brief      Example entry point.
///
/// \param      argc        Number of command-line arguments.
/// \param      argv        Command-line arguments: a CSV path, a column name,
///                         and an optional output path.
///
/// \return     EXIT_SUCCESS if the sorted file was written; EXIT_FAILURE otherwise.
///
int main(int argc, const char *argv[]) {
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: %s <file.csv> <column> [output.csv]\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *const output = argc == 4 ? argv[3] : NULL;
    return sort_file(argv[1], argv[2], output) == STATUS_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
