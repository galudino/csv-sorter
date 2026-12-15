///
/// \file       csv_reader_tests.cpp
/// \brief      Unit tests for the CSV tokenizer.
///
/// \details    Every case runs at several chunk sizes, down to one byte, so
///             each field, enclosure, and escape is split across chunks at
///             every possible point.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include "test_files.hpp"

#include <csv_sorter/csv_reader.h>

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace {

/// Chunk sizes each case runs at.
constexpr std::array<std::size_t, 5> chunk_sizes{1, 2, 3, 7, CSV_READER_DEFAULT_CHUNK_SIZE};

/// One record's fields.
using fields = std::vector<std::string>;

///
/// \brief      Everything a reader produced from one input.
///
struct parsed {
    status_code status = STATUS_OK; ///< Status of the last call to csv_reader_next().
    std::vector<fields> records;    ///< Each record's fields.
    std::vector<std::string> raw;   ///< Each record's raw text.
    std::vector<std::size_t> lines; ///< Line each record starts on.
};

///
/// \brief      Read every record of some input.
///
/// \param      input       CSV text.
/// \param      chunk_size  Bytes per read.
/// \param      dialect     Structural characters.
///
/// \return     The records, and the status that ended the reading.
///
parsed parse(std::string_view input, std::size_t chunk_size,
             csv_dialect dialect = csv_dialect_default()) {
    const temporary_file file(input);

    csv_reader reader;
    REQUIRE(csv_reader_init(&reader, file.descriptor(), dialect, chunk_size) == STATUS_OK);

    parsed result;
    bool has_record = false;
    while ((result.status = csv_reader_next(&reader, &has_record)) == STATUS_OK && has_record) {
        fields record;
        for (std::size_t i = 0; i < reader.field_count; ++i) {
            const csv_text field = csv_reader_field(&reader, i);
            record.emplace_back(field.text, field.length);
        }

        const csv_text raw = csv_reader_record(&reader);
        result.records.push_back(record);
        result.raw.emplace_back(raw.text, raw.length);
        result.lines.push_back(reader.record_line);
    }

    csv_reader_deinit(&reader);
    return result;
}

///
/// \brief      Check that some input reads as the expected records at every chunk size.
///
/// \param      input       CSV text.
/// \param      expected    Each record's fields.
/// \param      dialect     Structural characters.
///
void check_records(std::string_view input, const std::vector<fields> &expected,
                   csv_dialect dialect = csv_dialect_default()) {
    for (const std::size_t chunk_size : chunk_sizes) {
        CAPTURE(chunk_size);
        const parsed result = parse(input, chunk_size, dialect);
        CHECK(result.status == STATUS_OK);
        CHECK(result.records == expected);
    }
}

} // namespace

TEST_CASE("csv_reader reads the assignment's example") {
    check_records("food,calories,fat\nsoup,200,12\npie,500,25\ncelery,-10,0\n",
                  {{"food", "calories", "fat"},
                   {"soup", "200", "12"},
                   {"pie", "500", "25"},
                   {"celery", "-10", "0"}});
}

TEST_CASE("csv_reader reads a last record without a line break") {
    check_records("a,b\nc,d", {{"a", "b"}, {"c", "d"}});
}

TEST_CASE("csv_reader reads empty fields") {
    check_records("a,,\n,b,\n,,\n", {{"a", "", ""}, {"", "b", ""}, {"", "", ""}});
}

TEST_CASE("csv_reader reads CRLF line breaks as LF") {
    for (const std::size_t chunk_size : chunk_sizes) {
        CAPTURE(chunk_size);
        const parsed result = parse("a,b\r\nc,\"d\r\ne\"\r\n", chunk_size);
        CHECK(result.status == STATUS_OK);
        CHECK(result.records == std::vector<fields>{{"a", "b"}, {"c", "d\r\ne"}});
        CHECK(result.raw == std::vector<std::string>{"a,b", "c,\"d\r\ne\""});
    }
}

TEST_CASE("csv_reader keeps delimiters and line breaks inside an enclosure") {
    check_records(
        "title,year\n\"Crouching Tiger, Hidden Dragon\",2000\n\"line\none\",1\n",
        {{"title", "year"}, {"Crouching Tiger, Hidden Dragon", "2000"}, {"line\none", "1"}});
}

TEST_CASE("csv_reader reads a doubled enclosure as one literal enclosure") {
    check_records(R"("say ""hi""","""",x"y)"
                  "\n",
                  {{R"(say "hi")", "\"", "x\"y"}});
}

TEST_CASE("csv_reader reads an escaped character literally") {
    check_records(R"(a\,b,"c\"d",e\\f,"g\\")"
                  "\n",
                  {{"a,b", "c\"d", "e\\f", "g\\"}});
}

TEST_CASE("csv_reader takes a trailing escape literally") {
    check_records("a,b\\", {{"a", "b\\"}});
}

TEST_CASE("csv_reader reads backslashes literally when the escape is off") {
    csv_dialect dialect = csv_dialect_default();
    dialect.escape = '\0';
    check_records(R"(C:\dir\,"a\")"
                  "\n",
                  {{R"(C:\dir\)", R"(a\)"}}, dialect);
}

TEST_CASE("csv_reader reads other dialects") {
    const csv_dialect tabs{.delimiter = '\t', .enclosure = '\'', .escape = '\0'};
    check_records("a\t' b\tc '\t\td\n", {{"a", " b\tc ", "", "d"}}, tabs);
}

TEST_CASE("csv_reader trims whitespace outside an enclosure only") {
    check_records("  soup  , \" pie \" ,\t x y \t\n", {{"soup", " pie ", "x y"}});
}

TEST_CASE("csv_reader joins text after an enclosure to the field") {
    check_records("\"ab\"cd,\"ef\" gh,\"ij\"  \n", {{"abcd", "ef gh", "ij"}});
}

TEST_CASE("csv_reader skips blank lines") {
    check_records("\n\na,b\n\n  \t \r\nc,d\n\n", {{"a", "b"}, {"c", "d"}});
}

TEST_CASE("csv_reader reads nothing from empty input") {
    check_records("", {});
    check_records("\n \n", {});
}

TEST_CASE("csv_reader keeps each record's raw text") {
    for (const std::size_t chunk_size : chunk_sizes) {
        CAPTURE(chunk_size);
        const parsed result = parse(" a , \"b\nc\" \n\nd\\,e\n", chunk_size);
        CHECK(result.status == STATUS_OK);
        CHECK(result.raw == std::vector<std::string>{" a , \"b\nc\" ", "d\\,e"});
    }
}

TEST_CASE("csv_reader reports the line each record starts on") {
    for (const std::size_t chunk_size : chunk_sizes) {
        CAPTURE(chunk_size);
        const parsed result = parse("h\n\"a\nb\nc\"\n\n\nd\n", chunk_size);
        CHECK(result.status == STATUS_OK);
        CHECK(result.lines == std::vector<std::size_t>{1, 2, 7});
    }
}

TEST_CASE("csv_reader fails when the input ends inside an enclosure") {
    for (const std::string_view input : {"a,\"b\n", "a,\"b\\"}) {
        for (const std::size_t chunk_size : chunk_sizes) {
            CAPTURE(input);
            CAPTURE(chunk_size);
            const parsed result = parse(input, chunk_size);
            CHECK(result.status == STATUS_PARSE_ERROR);
            CHECK(result.records.empty());
        }
    }
}

TEST_CASE("csv_reader reads a field longer than many chunks") {
    const std::string longest(100'000, 'x');
    const parsed result = parse("a,\"" + longest + "\",b\n", 7);
    CHECK(result.status == STATUS_OK);
    CHECK(result.records == std::vector<fields>{{"a", longest, "b"}});
}

TEST_CASE("csv_reader_init rejects dialects it can't tell apart") {
    const std::array<csv_dialect, 6> invalid{{
        {.delimiter = ',', .enclosure = ',', .escape = '\\'},
        {.delimiter = ',', .enclosure = '"', .escape = '"'},
        {.delimiter = ',', .enclosure = '"', .escape = ','},
        {.delimiter = '\n', .enclosure = '"', .escape = '\\'},
        {.delimiter = ',', .enclosure = '\r', .escape = '\\'},
        {.delimiter = '\0', .enclosure = '"', .escape = '\\'},
    }};

    for (const csv_dialect &dialect : invalid) {
        csv_reader reader;
        CHECK(csv_reader_init(&reader, 0, dialect, 16) == STATUS_INVALID_ARGUMENT);
        csv_reader_deinit(&reader);
    }
}

TEST_CASE("csv_reader_init rejects bad chunk sizes and descriptors") {
    csv_reader reader;
    CHECK(csv_reader_init(&reader, 0, csv_dialect_default(), 0) == STATUS_INVALID_ARGUMENT);
    csv_reader_deinit(&reader);
    CHECK(csv_reader_init(&reader, 0, csv_dialect_default(), CSV_READER_MAXIMUM_CHUNK_SIZE + 1) ==
          STATUS_INVALID_ARGUMENT);
    csv_reader_deinit(&reader);
    CHECK(csv_reader_init(&reader, -1, csv_dialect_default(), 16) == STATUS_INVALID_ARGUMENT);
    csv_reader_deinit(&reader);
}
