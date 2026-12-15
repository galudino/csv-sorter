#
# Unit tests (doctest), and tests that run the application.
#

include(FetchContent)

FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.5.3
    GIT_SHALLOW    TRUE
    SYSTEM
)

FetchContent_MakeAvailable(doctest)

include("${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake")

add_executable(csv_sorter_tests
    csv_reader_tests.cpp
    csv_table_tests.cpp
)

target_link_libraries(csv_sorter_tests PRIVATE
    csv_sorter::csv
    csv_sorter::table
    doctest::doctest_with_main
)

csv_sorter_set_warnings(csv_sorter_tests)

doctest_discover_tests(csv_sorter_tests)

#
# Application tests: run simpleCSVsorter as the assignment does, and compare
# its output with the expected file in data/.
#

set(csv_sorter_data_dir "${PROJECT_SOURCE_DIR}/data")

foreach(column food calories)
    add_test(NAME "app/sorts food.csv by ${column}"
        COMMAND sh -c "\"$0\" -c ${column} < \"$1\" | cmp - \"$2\""
            "$<TARGET_FILE:simple_csv_sorter>"
            "${csv_sorter_data_dir}/food.csv"
            "${csv_sorter_data_dir}/food-sorted-${column}.csv"
    )
endforeach()

# Each failure must exit nonzero, print to stderr, and write nothing to stdout.
set(csv_sorter_failures
    "missing -c|"
    "missing column name|-c"
    "unknown flag|-d food"
    "unknown column|-c price"
)

foreach(failure IN LISTS csv_sorter_failures)
    string(REPLACE "|" ";" failure "${failure}")
    list(GET failure 0 name)
    list(GET failure 1 arguments)

    add_test(NAME "app/fails on ${name}"
        COMMAND sh -c "out=$(\"$0\" ${arguments} < \"$1\" 2>err) && exit 1; test -z \"$out\" && test -s err"
            "$<TARGET_FILE:simple_csv_sorter>"
            "${csv_sorter_data_dir}/food.csv"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )
endforeach()
