///
/// \file       csv_table_tests.c
/// \brief      Unit tests for loading, sorting, and writing tables.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include "test_files.h"
#include "test_harness.h"

#include <csv_sorter/csv_reader.h>
#include <csv_sorter/csv_table.h>
#include <csv_sorter/text_buffer.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

///
/// \brief      What sorting one input produced.
///
typedef struct sorted_csv {
    status_code status;    ///< First failure, or STATUS_OK.
    text_buffer output;    ///< What the table wrote.
    csv_key_kind key_kind; ///< How the keys compared.
    size_t record_line;    ///< Line of the record at fault, on failure.
} sorted_csv;

///
/// \brief      Load, sort, and write a CSV.
///
/// \param      input       CSV text.
/// \param      length      Its length in bytes.
/// \param      column      Column to sort by.
/// \param      result      Receives the sorted CSV, or the status that stopped
///                         it; release its output with text_buffer_deinit().
///
static void sort_csv_n(const char *input, size_t length, const char *column, sorted_csv *result) {
    temporary_file in;
    temporary_file out;
    temporary_file_init(&in, input, length);
    temporary_file_init(&out, NULL, 0);

    csv_reader reader;
    REQUIRE(csv_reader_init(&reader, temporary_file_descriptor(&in), csv_dialect_default(), 5) ==
            STATUS_OK);

    csv_table table;
    csv_table_init(&table);

    result->status = csv_table_load(&table, &reader, column);
    if (result->status == STATUS_OK) {
        result->status = csv_table_sort(&table);
    }
    if (result->status == STATUS_OK) {
        result->status = csv_table_write(&table, out.stream);
    }

    text_buffer_init(&result->output);
    temporary_file_contents(&out, &result->output);
    result->key_kind = table.key_kind;
    result->record_line = reader.record_line;

    csv_table_deinit(&table);
    csv_reader_deinit(&reader);
    temporary_file_deinit(&out);
    temporary_file_deinit(&in);
}

///
/// \brief      sort_csv_n() for a NUL-terminated input.
///
/// \param      input       CSV text.
/// \param      column      Column to sort by.
/// \param      result      Receives the sorted CSV.
///
static void sort_csv(const char *input, const char *column, sorted_csv *result) {
    sort_csv_n(input, strlen(input), column, result);
}

/// Check that a sorted CSV's output is some text.
#define CHECK_OUTPUT(result, expected)                                                             \
    CHECK_TEXT((result).output.data, (result).output.length, expected)

/// The example from the assignment.
static const char food[] = "food,calories,fat\nsoup,200,12\npie,500,25\ncelery,-10,0\n";

static void sorts_the_assignments_example_by_a_text_column(void) {
    sorted_csv result;
    sort_csv(food, "food", &result);
    CHECK(result.status == STATUS_OK);
    CHECK(result.key_kind == CSV_KEY_TEXT);
    CHECK_OUTPUT(result, "food,calories,fat\ncelery,-10,0\npie,500,25\nsoup,200,12\n");
    text_buffer_deinit(&result.output);
}

static void sorts_the_assignments_example_by_a_numeric_column(void) {
    sorted_csv result;
    sort_csv(food, "calories", &result);
    CHECK(result.status == STATUS_OK);
    CHECK(result.key_kind == CSV_KEY_NUMBER);
    CHECK_OUTPUT(result, "food,calories,fat\ncelery,-10,0\nsoup,200,12\npie,500,25\n");
    text_buffer_deinit(&result.output);
}

static void sorts_numbers_by_value_not_by_their_text(void) {
    sorted_csv result;
    sort_csv("n\n10\n9\n-1.5\n1e2\n.5\n+3\n", "n", &result);
    CHECK(result.key_kind == CSV_KEY_NUMBER);
    CHECK_OUTPUT(result, "n\n-1.5\n.5\n+3\n9\n10\n1e2\n");
    text_buffer_deinit(&result.output);
}

static void sorts_a_column_as_text_if_any_field_isnt_a_number(void) {
    const char *const others[] = {"ten", "inf", "nan", "0x10", "1.5.2", "-", "12abc"};

    for (size_t i = 0; i < sizeof(others) / sizeof(others[0]); ++i) {
        test_context("other = \"%s\"", others[i]);

        char input[64];
        (void)snprintf(input, sizeof(input), "n\n10\n9\n%s\n", others[i]);

        sorted_csv result;
        sort_csv(input, "n", &result);
        CHECK(result.key_kind == CSV_KEY_TEXT);
        text_buffer_deinit(&result.output);
    }

    test_context("%s", "");
    sorted_csv result;
    sort_csv("n\n10\n9\nten\n", "n", &result);
    CHECK_OUTPUT(result, "n\n10\n9\nten\n");
    text_buffer_deinit(&result.output);
}

static void puts_empty_fields_first_in_input_order(void) {
    sorted_csv result;
    sort_csv("k,id\n2,a\n,b\n1,c\n  ,d\n\"\",e\n", "k", &result);
    CHECK(result.key_kind == CSV_KEY_NUMBER);
    CHECK_OUTPUT(result, "k,id\n,b\n  ,d\n\"\",e\n1,c\n2,a\n");
    text_buffer_deinit(&result.output);
}

static void keeps_equal_keys_in_input_order(void) {
    sorted_csv result;
    sort_csv("k,id\nb,1\na,2\nb,3\na,4\n", "k", &result);
    CHECK_OUTPUT(result, "k,id\na,2\na,4\nb,1\nb,3\n");
    text_buffer_deinit(&result.output);
}

static void writes_each_record_as_it_was_read(void) {
    sorted_csv result;
    sort_csv("title, year\n\"Z, the movie\" , 1999\r\n  \"A\nB\",2001\n", "title", &result);
    CHECK(result.status == STATUS_OK);
    CHECK_OUTPUT(result, "title, year\n  \"A\nB\",2001\n\"Z, the movie\" , 1999\n");
    text_buffer_deinit(&result.output);
}

static void trims_no_break_spaces_from_keys(void) {
    // The IMDB data set ends each title with U+00A0.
    sorted_csv result;
    sort_csv("movie_title\nAvatar 2\xC2\xA0\nAvatar\xC2\xA0\n", "movie_title", &result);
    CHECK_OUTPUT(result, "movie_title\nAvatar\xC2\xA0\nAvatar 2\xC2\xA0\n");
    text_buffer_deinit(&result.output);
}

static void compares_keys_past_their_8_byte_prefixes(void) {
    sorted_csv result;
    sort_csv("k\nabcdefghij\nabcdefgh\nabcdefghi\nabcdefgh\nabcdefg\nabcdefgha\n", "k", &result);
    CHECK_OUTPUT(result, "k\nabcdefg\nabcdefgh\nabcdefgh\nabcdefgha\nabcdefghi\nabcdefghij\n");
    text_buffer_deinit(&result.output);
}

static void compares_bytes_as_unsigned_as_strcmp_does(void) {
    sorted_csv result;
    sort_csv("k\n\xC3\xA9t\xC3\xA9\nzoo\nZoo\n", "k", &result);
    CHECK_OUTPUT(result, "k\nZoo\nzoo\n\xC3\xA9t\xC3\xA9\n");
    text_buffer_deinit(&result.output);
}

static void finds_a_column_by_its_trimmed_unenclosed_name(void) {
    sorted_csv result;
    sort_csv(" \"food\" ,calories\npie,1\n", "food", &result);
    CHECK(result.status == STATUS_OK);
    text_buffer_deinit(&result.output);
}

static void reports_a_missing_column(void) {
    sorted_csv result;
    sort_csv(food, "price", &result);
    CHECK(result.status == STATUS_COLUMN_NOT_FOUND);
    CHECK(result.output.length == 0);
    text_buffer_deinit(&result.output);
}

static void reports_a_missing_header(void) {
    const char *const inputs[] = {"", "\n\n"};

    for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i) {
        test_context("input %zu", i);

        sorted_csv result;
        sort_csv(inputs[i], "food", &result);
        CHECK(result.status == STATUS_MISSING_HEADER);
        text_buffer_deinit(&result.output);
    }
}

static void reports_a_record_whose_field_count_differs_from_the_headers(void) {
    sorted_csv result;
    sort_csv("a,b\n1,2\n\n3,4,5\n", "a", &result);
    CHECK(result.status == STATUS_FIELD_COUNT_MISMATCH);
    CHECK(result.record_line == 4);
    CHECK(result.output.length == 0);
    text_buffer_deinit(&result.output);
}

static void writes_only_the_header_when_there_are_no_records(void) {
    sorted_csv result;
    sort_csv("a,b\n", "b", &result);
    CHECK_OUTPUT(result, "a,b\n");
    text_buffer_deinit(&result.output);
}

//------------------------------------------------------------------------------
// Randomized checks against a reference sort
//------------------------------------------------------------------------------

/// Number of rows in each randomized check.
enum { random_row_count = 2000 };

///
/// \brief      A small, seedable pseudorandom generator (xorshift64*).
///
/// \param      state       Generator state; nonzero.
///
/// \return     The next value.
///
static uint64_t next_random(uint64_t *state) {
    *state ^= *state >> 12;
    *state ^= *state << 25;
    *state ^= *state >> 27;
    return *state * UINT64_C(2685821657736338717);
}

///
/// \brief      Draw a random integer from a closed range.
///
/// \param      state       Generator state.
/// \param      low         Smallest value.
/// \param      high        Largest value.
///
/// \return     A value in [low, high].
///
static int random_between(uint64_t *state, int low, int high) {
    const uint64_t span = (uint64_t)(high - low) + 1;
    return low + (int)(next_random(state) % span);
}

///
/// \brief      Comparison for the reference sort: whether key a sorts before key b.
///
typedef bool (*key_before)(const char *a, const char *b);

///
/// \brief      Sort row indices by key with insertion sort: slow, but plainly stable.
///
/// \param      order       Indices to sort, in input order.
/// \param      keys        Each row's key.
/// \param      count       Number of rows.
/// \param      before      Whether one key sorts before another.
///
static void reference_sort(size_t *order, char *const *keys, size_t count, key_before before) {
    for (size_t i = 1; i < count; ++i) {
        const size_t moving = order[i];
        size_t j = i;
        while (j > 0 && before(keys[moving], keys[order[j - 1]])) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = moving;
    }
}

///
/// \brief      Append a "key,index" record.
///
/// \param      buffer      Buffer to append to.
/// \param      key         Key text.
/// \param      index       Row index.
///
static void append_record(text_buffer *buffer, const char *key, size_t index) {
    char line[64];
    const int length = snprintf(line, sizeof(line), "%s,%zu\n", key, index);
    REQUIRE(length > 0 && (size_t)length < sizeof(line));
    REQUIRE(text_buffer_append(buffer, line, (size_t)length) == STATUS_OK);
}

///
/// \brief      Sort random keys with the table and with the reference sort, and compare.
///
/// \param      keys        Each row's key.
/// \param      before      Whether one key sorts before another.
/// \param      kind        How the table should compare the keys.
///
static void check_against_reference(char *const *keys, key_before before, csv_key_kind kind) {
    static const char header[] = "key,index\n";

    text_buffer input;
    text_buffer expected;
    text_buffer_init(&input);
    text_buffer_init(&expected);
    REQUIRE(text_buffer_append(&input, header, strlen(header)) == STATUS_OK);
    REQUIRE(text_buffer_append(&expected, header, strlen(header)) == STATUS_OK);

    size_t order[random_row_count];
    for (size_t i = 0; i < random_row_count; ++i) {
        append_record(&input, keys[i], i);
        order[i] = i;
    }

    reference_sort(order, keys, random_row_count, before);
    for (size_t i = 0; i < random_row_count; ++i) {
        append_record(&expected, keys[order[i]], order[i]);
    }
    REQUIRE(text_buffer_push(&expected, '\0') == STATUS_OK);

    sorted_csv result;
    sort_csv_n(input.data, input.length, "key", &result);
    CHECK(result.key_kind == kind);
    CHECK_OUTPUT(result, expected.data);

    text_buffer_deinit(&result.output);
    text_buffer_deinit(&expected);
    text_buffer_deinit(&input);
}

///
/// \brief      Text order, as strcmp() gives it.
///
static bool text_before(const char *a, const char *b) { return strcmp(a, b) < 0; }

///
/// \brief      Numeric order, with empty keys first.
///
static bool number_before(const char *a, const char *b) {
    if (a[0] == '\0' || b[0] == '\0') {
        return a[0] == '\0' && b[0] != '\0';
    }
    return strtol(a, NULL, 10) < strtol(b, NULL, 10);
}

static void sorts_like_a_stable_sort_with_strcmp_on_random_text(void) {
    uint64_t state = 214;

    // Short keys from a small alphabet tie often, and straddle the 8-byte prefix.
    static char storage[random_row_count][16];
    char *keys[random_row_count];
    for (size_t i = 0; i < random_row_count; ++i) {
        const int length = random_between(&state, 0, 12);
        for (int j = 0; j < length; ++j) {
            storage[i][j] = (char)random_between(&state, 'a', 'c');
        }
        storage[i][length] = '\0';
        keys[i] = storage[i];
    }

    check_against_reference(keys, text_before, CSV_KEY_TEXT);
}

static void sorts_like_a_stable_sort_by_value_on_random_numbers(void) {
    uint64_t state = 2018;

    // About one key in ten is empty.
    static char storage[random_row_count][16];
    char *keys[random_row_count];
    for (size_t i = 0; i < random_row_count; ++i) {
        if (random_between(&state, 0, 9) == 0) {
            storage[i][0] = '\0';
        } else {
            (void)snprintf(storage[i], sizeof(storage[i]), "%d", random_between(&state, -50, 50));
        }
        keys[i] = storage[i];
    }

    check_against_reference(keys, number_before, CSV_KEY_NUMBER);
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
        {"csv_table sorts the assignment's example by a text column",
         sorts_the_assignments_example_by_a_text_column},
        {"csv_table sorts the assignment's example by a numeric column",
         sorts_the_assignments_example_by_a_numeric_column},
        {"csv_table sorts numbers by value, not by their text",
         sorts_numbers_by_value_not_by_their_text},
        {"csv_table sorts a column as text if any field isn't a number",
         sorts_a_column_as_text_if_any_field_isnt_a_number},
        {"csv_table puts empty fields first, in input order",
         puts_empty_fields_first_in_input_order},
        {"csv_table keeps equal keys in input order", keeps_equal_keys_in_input_order},
        {"csv_table writes each record as it was read", writes_each_record_as_it_was_read},
        {"csv_table trims no-break spaces from keys", trims_no_break_spaces_from_keys},
        {"csv_table compares keys past their 8-byte prefixes",
         compares_keys_past_their_8_byte_prefixes},
        {"csv_table compares bytes as unsigned, as strcmp does",
         compares_bytes_as_unsigned_as_strcmp_does},
        {"csv_table finds a column by its trimmed, unenclosed name",
         finds_a_column_by_its_trimmed_unenclosed_name},
        {"csv_table reports a missing column", reports_a_missing_column},
        {"csv_table reports a missing header", reports_a_missing_header},
        {"csv_table reports a record whose field count differs from the header's",
         reports_a_record_whose_field_count_differs_from_the_headers},
        {"csv_table writes only the header when there are no records",
         writes_only_the_header_when_there_are_no_records},
        {"csv_table sorts like a stable sort with strcmp, on random text",
         sorts_like_a_stable_sort_with_strcmp_on_random_text},
        {"csv_table sorts like a stable sort by value, on random numbers",
         sorts_like_a_stable_sort_by_value_on_random_numbers},
    };

    return test_main(argc, argv, cases, sizeof(cases) / sizeof(cases[0]));
}
