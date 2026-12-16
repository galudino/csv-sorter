///
/// \file       csv_reader_tests.c
/// \brief      Unit tests for the CSV tokenizer.
///
/// \details    Every case runs at several chunk sizes, down to one byte, so
///             each field, enclosure, and escape is split across chunks at
///             every possible point.
///
///             Records are compared as text: each field in brackets, one
///             record per line, so "a,b\nc,d" reads as "[a][b]\n[c][d]\n".
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include "test_files.h"
#include "test_harness.h"

#include <csv_sorter/csv_reader.h>
#include <csv_sorter/text_buffer.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Chunk sizes each case runs at.
static const size_t chunk_sizes[] = {1, 2, 3, 7, CSV_READER_DEFAULT_CHUNK_SIZE};

/// Number of chunk sizes.
#define CHUNK_SIZE_COUNT (sizeof(chunk_sizes) / sizeof(chunk_sizes[0]))

///
/// \brief      Everything a reader produced from one input, as text.
///
typedef struct parsed {
    status_code status;  ///< Status of the last call to csv_reader_next().
    text_buffer records; ///< Each record's fields in brackets, one record per line.
    text_buffer raw;     ///< Each record's raw text in angle brackets.
    text_buffer lines;   ///< Line each record starts on, in brackets.
} parsed;

///
/// \brief      Release what parse() produced.
///
/// \param      self        Result to release.
///
static void parsed_deinit(parsed *self) {
    text_buffer_deinit(&self->records);
    text_buffer_deinit(&self->raw);
    text_buffer_deinit(&self->lines);
}

///
/// \brief      Append text in brackets.
///
/// \param      buffer      Buffer to append to.
/// \param      open        Opening bracket.
/// \param      text        Text to append.
/// \param      close       Closing bracket.
///
static void append_bracketed(text_buffer *buffer, char open, csv_text text, char close) {
    REQUIRE(text_buffer_push(buffer, open) == STATUS_OK);
    REQUIRE(text_buffer_append(buffer, text.text, text.length) == STATUS_OK);
    REQUIRE(text_buffer_push(buffer, close) == STATUS_OK);
}

///
/// \brief      Read every record of some input.
///
/// \param      input       CSV text.
/// \param      length      Its length in bytes.
/// \param      chunk_size  Bytes per read.
/// \param      dialect     Structural characters.
/// \param      result      Receives the records, and the status that ended the
///                         reading; release it with parsed_deinit().
///
static void parse(const char *input, size_t length, size_t chunk_size, csv_dialect dialect,
                  parsed *result) {
    text_buffer_init(&result->records);
    text_buffer_init(&result->raw);
    text_buffer_init(&result->lines);

    temporary_file file;
    temporary_file_init(&file, input, length);

    csv_reader reader;
    REQUIRE(csv_reader_init(&reader, temporary_file_descriptor(&file), dialect, chunk_size) ==
            STATUS_OK);

    bool has_record = false;
    while ((result->status = csv_reader_next(&reader, &has_record)) == STATUS_OK && has_record) {
        for (size_t i = 0; i < reader.field_count; ++i) {
            append_bracketed(&result->records, '[', csv_reader_field(&reader, i), ']');
        }
        REQUIRE(text_buffer_push(&result->records, '\n') == STATUS_OK);

        append_bracketed(&result->raw, '<', csv_reader_record(&reader), '>');

        char line[32];
        const int line_length = snprintf(line, sizeof(line), "[%zu]", reader.record_line);
        REQUIRE(text_buffer_append(&result->lines, line, (size_t)line_length) == STATUS_OK);
    }

    csv_reader_deinit(&reader);
    temporary_file_deinit(&file);
}

///
/// \brief      Check that some input reads as the expected records at every chunk size.
///
/// \param      input       CSV text.
/// \param      expected    Each record's fields in brackets, one record per line.
/// \param      dialect     Structural characters.
///
static void check_records_in(const char *input, const char *expected, csv_dialect dialect) {
    for (size_t i = 0; i < CHUNK_SIZE_COUNT; ++i) {
        test_context("chunk_size = %zu", chunk_sizes[i]);

        parsed result;
        parse(input, strlen(input), chunk_sizes[i], dialect, &result);
        CHECK(result.status == STATUS_OK);
        CHECK_TEXT(result.records.data, result.records.length, expected);
        parsed_deinit(&result);
    }
}

///
/// \brief      check_records_in() with the default dialect.
///
/// \param      input       CSV text.
/// \param      expected    Each record's fields in brackets, one record per line.
///
static void check_records(const char *input, const char *expected) {
    check_records_in(input, expected, csv_dialect_default());
}

static void reads_the_assignments_example(void) {
    check_records("food,calories,fat\nsoup,200,12\npie,500,25\ncelery,-10,0\n",
                  "[food][calories][fat]\n"
                  "[soup][200][12]\n"
                  "[pie][500][25]\n"
                  "[celery][-10][0]\n");
}

static void reads_a_last_record_without_a_line_break(void) {
    check_records("a,b\nc,d", "[a][b]\n[c][d]\n");
}

static void reads_empty_fields(void) {
    check_records("a,,\n,b,\n,,\n", "[a][][]\n[][b][]\n[][][]\n");
}

static void reads_crlf_line_breaks_as_lf(void) {
    for (size_t i = 0; i < CHUNK_SIZE_COUNT; ++i) {
        test_context("chunk_size = %zu", chunk_sizes[i]);

        const char *input = "a,b\r\nc,\"d\r\ne\"\r\n";
        parsed result;
        parse(input, strlen(input), chunk_sizes[i], csv_dialect_default(), &result);
        CHECK(result.status == STATUS_OK);
        CHECK_TEXT(result.records.data, result.records.length, "[a][b]\n[c][d\r\ne]\n");
        CHECK_TEXT(result.raw.data, result.raw.length, "<a,b><c,\"d\r\ne\">");
        parsed_deinit(&result);
    }
}

static void keeps_delimiters_and_line_breaks_inside_an_enclosure(void) {
    check_records("title,year\n\"Crouching Tiger, Hidden Dragon\",2000\n\"line\none\",1\n",
                  "[title][year]\n"
                  "[Crouching Tiger, Hidden Dragon][2000]\n"
                  "[line\none][1]\n");
}

static void reads_a_doubled_enclosure_as_one_literal_enclosure(void) {
    // "say ""hi""","""",x"y
    check_records("\"say \"\"hi\"\"\",\"\"\"\",x\"y\n", "[say \"hi\"][\"][x\"y]\n");
}

static void reads_an_escaped_character_literally(void) {
    // a\,b,"c\"d",e\\f,"g\\"
    check_records("a\\,b,\"c\\\"d\",e\\\\f,\"g\\\\\"\n", "[a,b][c\"d][e\\f][g\\]\n");
}

static void takes_a_trailing_escape_literally(void) { check_records("a,b\\", "[a][b\\]\n"); }

static void reads_backslashes_literally_when_the_escape_is_off(void) {
    csv_dialect dialect = csv_dialect_default();
    dialect.escape = '\0';

    // C:\dir\,"a\"
    check_records_in("C:\\dir\\,\"a\\\"\n", "[C:\\dir\\][a\\]\n", dialect);
}

static void reads_other_dialects(void) {
    const csv_dialect tabs = {.delimiter = '\t', .enclosure = '\'', .escape = '\0'};
    check_records_in("a\t' b\tc '\t\td\n", "[a][ b\tc ][][d]\n", tabs);
}

static void trims_whitespace_outside_an_enclosure_only(void) {
    check_records("  soup  , \" pie \" ,\t x y \t\n", "[soup][ pie ][x y]\n");
}

static void joins_text_after_an_enclosure_to_the_field(void) {
    check_records("\"ab\"cd,\"ef\" gh,\"ij\"  \n", "[abcd][ef gh][ij]\n");
}

static void skips_blank_lines(void) {
    check_records("\n\na,b\n\n  \t \r\nc,d\n\n", "[a][b]\n[c][d]\n");
}

static void reads_nothing_from_empty_input(void) {
    check_records("", "");
    check_records("\n \n", "");
}

static void keeps_each_records_raw_text(void) {
    for (size_t i = 0; i < CHUNK_SIZE_COUNT; ++i) {
        test_context("chunk_size = %zu", chunk_sizes[i]);

        const char *input = " a , \"b\nc\" \n\nd\\,e\n";
        parsed result;
        parse(input, strlen(input), chunk_sizes[i], csv_dialect_default(), &result);
        CHECK(result.status == STATUS_OK);
        CHECK_TEXT(result.raw.data, result.raw.length, "< a , \"b\nc\" ><d\\,e>");
        parsed_deinit(&result);
    }
}

static void reports_the_line_each_record_starts_on(void) {
    for (size_t i = 0; i < CHUNK_SIZE_COUNT; ++i) {
        test_context("chunk_size = %zu", chunk_sizes[i]);

        const char *input = "h\n\"a\nb\nc\"\n\n\nd\n";
        parsed result;
        parse(input, strlen(input), chunk_sizes[i], csv_dialect_default(), &result);
        CHECK(result.status == STATUS_OK);
        CHECK_TEXT(result.lines.data, result.lines.length, "[1][2][7]");
        parsed_deinit(&result);
    }
}

static void fails_when_the_input_ends_inside_an_enclosure(void) {
    const char *const inputs[] = {"a,\"b\n", "a,\"b\\"};

    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i) {
        for (size_t j = 0; j < CHUNK_SIZE_COUNT; ++j) {
            test_context("input %zu, chunk_size = %zu", i, chunk_sizes[j]);

            parsed result;
            parse(inputs[i], strlen(inputs[i]), chunk_sizes[j], csv_dialect_default(), &result);
            CHECK(result.status == STATUS_PARSE_ERROR);
            CHECK(result.records.length == 0);
            parsed_deinit(&result);
        }
    }
}

static void reads_a_field_longer_than_many_chunks(void) {
    enum { longest = 100000 };

    // The field, then a,"xxx...",b and [a][xxx...][b]; 16 bytes covers the
    // punctuation and the NUL of each.
    char *field = malloc(longest + 1);
    char *input = malloc(longest + 16);
    char *expected = malloc(longest + 16);
    REQUIRE(field != NULL && input != NULL && expected != NULL);

    memset(field, 'x', longest);
    field[longest] = '\0';
    (void)snprintf(input, longest + 16, "a,\"%s\",b\n", field);
    (void)snprintf(expected, longest + 16, "[a][%s][b]\n", field);

    parsed result;
    parse(input, strlen(input), 7, csv_dialect_default(), &result);
    CHECK(result.status == STATUS_OK);
    CHECK_TEXT(result.records.data, result.records.length, expected);
    parsed_deinit(&result);

    free(expected);
    free(input);
    free(field);
}

static void init_rejects_dialects_it_cant_tell_apart(void) {
    const csv_dialect invalid[] = {
        {.delimiter = ',', .enclosure = ',', .escape = '\\'},
        {.delimiter = ',', .enclosure = '"', .escape = '"'},
        {.delimiter = ',', .enclosure = '"', .escape = ','},
        {.delimiter = '\n', .enclosure = '"', .escape = '\\'},
        {.delimiter = ',', .enclosure = '\r', .escape = '\\'},
        {.delimiter = '\0', .enclosure = '"', .escape = '\\'},
    };

    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        test_context("dialect %zu", i);

        csv_reader reader;
        CHECK(csv_reader_init(&reader, 0, invalid[i], 16) == STATUS_INVALID_ARGUMENT);
        csv_reader_deinit(&reader);
    }
}

static void init_rejects_bad_chunk_sizes_and_descriptors(void) {
    csv_reader reader;
    CHECK(csv_reader_init(&reader, 0, csv_dialect_default(), 0) == STATUS_INVALID_ARGUMENT);
    csv_reader_deinit(&reader);
    CHECK(csv_reader_init(&reader, 0, csv_dialect_default(), CSV_READER_MAXIMUM_CHUNK_SIZE + 1) ==
          STATUS_INVALID_ARGUMENT);
    csv_reader_deinit(&reader);
    CHECK(csv_reader_init(&reader, -1, csv_dialect_default(), 16) == STATUS_INVALID_ARGUMENT);
    csv_reader_deinit(&reader);
}

///
/// \brief      Test entry point.
///
/// \param      argc        Number of command-line arguments.
/// \param      argv        Command-line arguments; see test_main().
///
/// \return     EXIT_SUCCESS if every selected test case passed.
///
int main(int argc, const char *argv[]) {
    static const test_case cases[] = {
        {"csv_reader reads the assignment's example", reads_the_assignments_example},
        {"csv_reader reads a last record without a line break",
         reads_a_last_record_without_a_line_break},
        {"csv_reader reads empty fields", reads_empty_fields},
        {"csv_reader reads CRLF line breaks as LF", reads_crlf_line_breaks_as_lf},
        {"csv_reader keeps delimiters and line breaks inside an enclosure",
         keeps_delimiters_and_line_breaks_inside_an_enclosure},
        {"csv_reader reads a doubled enclosure as one literal enclosure",
         reads_a_doubled_enclosure_as_one_literal_enclosure},
        {"csv_reader reads an escaped character literally", reads_an_escaped_character_literally},
        {"csv_reader takes a trailing escape literally", takes_a_trailing_escape_literally},
        {"csv_reader reads backslashes literally when the escape is off",
         reads_backslashes_literally_when_the_escape_is_off},
        {"csv_reader reads other dialects", reads_other_dialects},
        {"csv_reader trims whitespace outside an enclosure only",
         trims_whitespace_outside_an_enclosure_only},
        {"csv_reader joins text after an enclosure to the field",
         joins_text_after_an_enclosure_to_the_field},
        {"csv_reader skips blank lines", skips_blank_lines},
        {"csv_reader reads nothing from empty input", reads_nothing_from_empty_input},
        {"csv_reader keeps each record's raw text", keeps_each_records_raw_text},
        {"csv_reader reports the line each record starts on",
         reports_the_line_each_record_starts_on},
        {"csv_reader fails when the input ends inside an enclosure",
         fails_when_the_input_ends_inside_an_enclosure},
        {"csv_reader reads a field longer than many chunks", reads_a_field_longer_than_many_chunks},
        {"csv_reader_init rejects dialects it can't tell apart",
         init_rejects_dialects_it_cant_tell_apart},
        {"csv_reader_init rejects bad chunk sizes and descriptors",
         init_rejects_bad_chunk_sizes_and_descriptors},
    };

    return test_main(argc, argv, cases, sizeof(cases) / sizeof(cases[0]));
}
