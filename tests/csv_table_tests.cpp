///
/// \file       csv_table_tests.cpp
/// \brief      Unit tests for loading, sorting, and writing tables.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include "test_files.hpp"

#include <csv_sorter/csv_reader.h>
#include <csv_sorter/csv_table.h>

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace {

///
/// \brief      What sorting one input produced.
///
struct sorted_csv {
    status_code status = STATUS_OK;       ///< First failure, or STATUS_OK.
    std::string output;                   ///< What the table wrote.
    csv_key_kind key_kind = CSV_KEY_TEXT; ///< How the keys compared.
    std::size_t record_line = 0;          ///< Line of the record at fault, on failure.
};

///
/// \brief      Load, sort, and write a CSV.
///
/// \param      input       CSV text.
/// \param      column      Column to sort by.
///
/// \return     The sorted CSV, or the status that stopped it.
///
sorted_csv sort_csv(std::string_view input, const char *column) {
    const temporary_file in(input);
    const temporary_file out;

    csv_reader reader;
    REQUIRE(csv_reader_init(&reader, in.descriptor(), csv_dialect_default(), 5) == STATUS_OK);

    csv_table table;
    csv_table_init(&table);

    sorted_csv result;
    result.status = csv_table_load(&table, &reader, column);
    if (result.status == STATUS_OK) {
        result.status = csv_table_sort(&table);
    }
    if (result.status == STATUS_OK) {
        result.status = csv_table_write(&table, out.stream());
    }

    result.output = out.contents();
    result.key_kind = table.key_kind;
    result.record_line = reader.record_line;

    csv_table_deinit(&table);
    csv_reader_deinit(&reader);
    return result;
}

/// The example from the assignment.
constexpr std::string_view food = "food,calories,fat\nsoup,200,12\npie,500,25\ncelery,-10,0\n";

} // namespace

TEST_CASE("csv_table sorts the assignment's example by a text column") {
    const sorted_csv result = sort_csv(food, "food");
    CHECK(result.status == STATUS_OK);
    CHECK(result.key_kind == CSV_KEY_TEXT);
    CHECK(result.output == "food,calories,fat\ncelery,-10,0\npie,500,25\nsoup,200,12\n");
}

TEST_CASE("csv_table sorts the assignment's example by a numeric column") {
    const sorted_csv result = sort_csv(food, "calories");
    CHECK(result.status == STATUS_OK);
    CHECK(result.key_kind == CSV_KEY_NUMBER);
    CHECK(result.output == "food,calories,fat\ncelery,-10,0\nsoup,200,12\npie,500,25\n");
}

TEST_CASE("csv_table sorts numbers by value, not by their text") {
    const sorted_csv result = sort_csv("n\n10\n9\n-1.5\n1e2\n.5\n+3\n", "n");
    CHECK(result.key_kind == CSV_KEY_NUMBER);
    CHECK(result.output == "n\n-1.5\n.5\n+3\n9\n10\n1e2\n");
}

TEST_CASE("csv_table sorts a column as text if any field isn't a number") {
    for (const std::string_view other : {"ten", "inf", "nan", "0x10", "1.5.2", "-", "12abc"}) {
        CAPTURE(other);
        const std::string input = "n\n10\n9\n" + std::string(other) + "\n";
        const sorted_csv result = sort_csv(input, "n");
        CHECK(result.key_kind == CSV_KEY_TEXT);
    }

    CHECK(sort_csv("n\n10\n9\nten\n", "n").output == "n\n10\n9\nten\n");
}

TEST_CASE("csv_table puts empty fields first, in input order") {
    const sorted_csv result = sort_csv("k,id\n2,a\n,b\n1,c\n  ,d\n\"\",e\n", "k");
    CHECK(result.key_kind == CSV_KEY_NUMBER);
    CHECK(result.output == "k,id\n,b\n  ,d\n\"\",e\n1,c\n2,a\n");
}

TEST_CASE("csv_table keeps equal keys in input order") {
    const sorted_csv result = sort_csv("k,id\nb,1\na,2\nb,3\na,4\n", "k");
    CHECK(result.output == "k,id\na,2\na,4\nb,1\nb,3\n");
}

TEST_CASE("csv_table writes each record as it was read") {
    const std::string input = "title, year\n\"Z, the movie\" , 1999\r\n  \"A\nB\",2001\n";
    const sorted_csv result = sort_csv(input, "title");
    CHECK(result.status == STATUS_OK);
    CHECK(result.output == "title, year\n  \"A\nB\",2001\n\"Z, the movie\" , 1999\n");
}

TEST_CASE("csv_table trims no-break spaces from keys") {
    // The IMDB data set ends each title with U+00A0.
    const std::string input = "movie_title\nAvatar 2\xC2\xA0\nAvatar\xC2\xA0\n";
    const sorted_csv result = sort_csv(input, "movie_title");
    CHECK(result.output == "movie_title\nAvatar\xC2\xA0\nAvatar 2\xC2\xA0\n");
}

TEST_CASE("csv_table compares keys past their 8-byte prefixes") {
    const sorted_csv result =
        sort_csv("k\nabcdefghij\nabcdefgh\nabcdefghi\nabcdefgh\nabcdefg\nabcdefgha\n", "k");
    CHECK(result.output == "k\nabcdefg\nabcdefgh\nabcdefgh\nabcdefgha\nabcdefghi\nabcdefghij\n");
}

TEST_CASE("csv_table compares bytes as unsigned, as strcmp does") {
    const sorted_csv result = sort_csv("k\n\xC3\xA9t\xC3\xA9\nzoo\nZoo\n", "k");
    CHECK(result.output == "k\nZoo\nzoo\n\xC3\xA9t\xC3\xA9\n");
}

TEST_CASE("csv_table finds a column by its trimmed, unenclosed name") {
    CHECK(sort_csv(" \"food\" ,calories\npie,1\n", "food").status == STATUS_OK);
}

TEST_CASE("csv_table reports a missing column") {
    const sorted_csv result = sort_csv(food, "price");
    CHECK(result.status == STATUS_COLUMN_NOT_FOUND);
    CHECK(result.output.empty());
}

TEST_CASE("csv_table reports a missing header") {
    CHECK(sort_csv("", "food").status == STATUS_MISSING_HEADER);
    CHECK(sort_csv("\n\n", "food").status == STATUS_MISSING_HEADER);
}

TEST_CASE("csv_table reports a record whose field count differs from the header's") {
    const sorted_csv result = sort_csv("a,b\n1,2\n\n3,4,5\n", "a");
    CHECK(result.status == STATUS_FIELD_COUNT_MISMATCH);
    CHECK(result.record_line == 4);
    CHECK(result.output.empty());
}

TEST_CASE("csv_table writes only the header when there are no records") {
    CHECK(sort_csv("a,b\n", "b").output == "a,b\n");
}

TEST_CASE("csv_table sorts like a stable sort with strcmp, on random text") {
    std::mt19937 random(214);
    std::uniform_int_distribution<int> length(0, 12);
    std::uniform_int_distribution<int> letter('a', 'c');

    // Short keys from a small alphabet tie often, and straddle the 8-byte prefix.
    std::vector<std::string> keys(2000);
    for (std::string &key : keys) {
        key.resize(static_cast<std::size_t>(length(random)));
        for (char &c : key) {
            c = static_cast<char>(letter(random));
        }
    }

    std::string input = "key,index\n";
    for (std::size_t i = 0; i < keys.size(); ++i) {
        input += keys[i] + "," + std::to_string(i) + "\n";
    }

    std::vector<std::size_t> order(keys.size());
    for (std::size_t i = 0; i < order.size(); ++i) {
        order[i] = i;
    }
    std::ranges::stable_sort(order, [&](std::size_t a, std::size_t b) {
        return std::strcmp(keys[a].c_str(), keys[b].c_str()) < 0;
    });

    std::string expected = "key,index\n";
    for (const std::size_t i : order) {
        expected += keys[i] + "," + std::to_string(i) + "\n";
    }

    const sorted_csv result = sort_csv(input, "key");
    CHECK(result.key_kind == CSV_KEY_TEXT);
    CHECK(result.output == expected);
}

TEST_CASE("csv_table sorts like a stable sort by value, on random numbers") {
    std::mt19937 random(2018);
    std::uniform_int_distribution<int> value(-50, 50);
    std::bernoulli_distribution empty(0.1);

    std::vector<std::string> keys(2000);
    for (std::string &key : keys) {
        key = empty(random) ? "" : std::to_string(value(random));
    }

    std::string input = "key,index\n";
    for (std::size_t i = 0; i < keys.size(); ++i) {
        input += keys[i] + "," + std::to_string(i) + "\n";
    }

    std::vector<std::size_t> order(keys.size());
    for (std::size_t i = 0; i < order.size(); ++i) {
        order[i] = i;
    }
    std::ranges::stable_sort(order, [&](std::size_t a, std::size_t b) {
        if (keys[a].empty() || keys[b].empty()) {
            return keys[a].empty() && !keys[b].empty();
        }
        return std::atoi(keys[a].c_str()) < std::atoi(keys[b].c_str());
    });

    std::string expected = "key,index\n";
    for (const std::size_t i : order) {
        expected += keys[i] + "," + std::to_string(i) + "\n";
    }

    const sorted_csv result = sort_csv(input, "key");
    CHECK(result.key_kind == CSV_KEY_NUMBER);
    CHECK(result.output == expected);
}
