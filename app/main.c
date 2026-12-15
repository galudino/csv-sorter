///
/// \file       main.c
/// \ingroup    app
/// \brief      Entry point for simpleCSVsorter.
///
/// \details    Reads a CSV from standard input, sorts its records by one
///             column, and writes the result to standard output.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/csv_reader.h>
#include <csv_sorter/csv_table.h>
#include <csv_sorter/status_code.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

///
/// \brief      Print command-line usage to stderr.
///
/// \param      program     Program name to show, usually argv[0].
///
static void print_usage(const char *program) {
    fprintf(stderr,
            "Usage: %s -c <column>\n"
            "\n"
            "Reads a CSV from standard input and writes it to standard output, with its\n"
            "records sorted by <column>, ascending. The header stays first.\n"
            "\n"
            "  -c <column>   Name of the column to sort by, as the header spells it.\n"
            "\n"
            "A column sorts numerically if every non-empty field in it is a number, and\n"
            "byte by byte (as strcmp does) otherwise. Empty fields sort first. Records\n"
            "with equal fields keep their input order.\n"
            "\n"
            "Example: cat movie_metadata.csv | %s -c movie_title > sorted.csv\n",
            program, program);
}

///
/// \brief      Parse the command line.
///
/// \param      argc        Number of arguments.
/// \param      argv        Arguments.
/// \param      column      Receives the name of the column to sort by.
///
/// \return     True if the arguments are valid.
///
static bool parse_arguments(int argc, const char *argv[], const char **column) {
    if (argc != 3 || strcmp(argv[1], "-c") != 0 || argv[2][0] == '\0') {
        return false;
    }

    *column = argv[2];
    return true;
}

///
/// \brief      Explain why the input could not be loaded.
///
/// \param      status      Status from csv_table_load().
/// \param      reader      Reader, positioned at the record at fault.
/// \param      table       Table, holding the header's field count.
/// \param      column      Name of the column to sort by.
///
static void report_load_error(status_code status, const csv_reader *reader, const csv_table *table,
                              const char *column) {
    switch (status) {
    case STATUS_MISSING_HEADER:
        fprintf(stderr, "The input is empty: expected a header record.\n");
        break;
    case STATUS_COLUMN_NOT_FOUND:
        fprintf(stderr, "The header has no column named '%s'.\n", column);
        break;
    case STATUS_FIELD_COUNT_MISMATCH:
        fprintf(stderr, "Line %zu: expected %zu fields, as in the header, but found %zu.\n",
                reader->record_line, table->column_count, reader->field_count);
        break;
    case STATUS_PARSE_ERROR:
        fprintf(stderr, "Line %zu: the input ends inside an enclosed field.\n",
                reader->record_line);
        break;
    default:
        fprintf(stderr, "Could not read standard input: %s.\n", status_code_string(status));
        break;
    }
}

///
/// \brief      Application entry point.
///
/// \param      argc        Number of command-line arguments.
/// \param      argv        Command-line arguments.
///
/// \return     EXIT_SUCCESS if the sorted CSV was written; EXIT_FAILURE
///             otherwise, having written nothing to standard output unless
///             the write itself failed.
///
int main(int argc, const char *argv[]) {
    const char *column = NULL;
    if (!parse_arguments(argc, argv, &column)) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    csv_reader reader;
    status_code status = csv_reader_init(&reader, STDIN_FILENO, csv_dialect_default(),
                                         CSV_READER_DEFAULT_CHUNK_SIZE);
    if (status != STATUS_OK) {
        fprintf(stderr, "Could not start reading: %s.\n", status_code_string(status));
        csv_reader_deinit(&reader);
        return EXIT_FAILURE;
    }

    // Everything is read before anything is written, so a bad input leaves
    // standard output empty.
    csv_table table;
    csv_table_init(&table);

    status = csv_table_load(&table, &reader, column);
    if (status != STATUS_OK) {
        report_load_error(status, &reader, &table, column);
    }

    if (status == STATUS_OK) {
        status = csv_table_sort(&table);
        if (status != STATUS_OK) {
            fprintf(stderr, "Could not sort: %s.\n", status_code_string(status));
        }
    }

    if (status == STATUS_OK) {
        status = csv_table_write(&table, stdout);
        if (status != STATUS_OK) {
            fprintf(stderr, "Could not write standard output: %s.\n", status_code_string(status));
        }
    }

    csv_table_deinit(&table);
    csv_reader_deinit(&reader);

    return status == STATUS_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
