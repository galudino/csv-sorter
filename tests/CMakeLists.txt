#
# Unit tests: one executable per component, on a small harness of our own
# (test_harness.h), so the tests are C17 like everything else and need no
# downloads. Each executable prints a PASS or FAIL line per test case; give it
# part of a test case's name to run only the cases that match.
#

add_library(csv_sorter_test_harness STATIC
    test_harness.c
    test_files.c
)

target_link_libraries(csv_sorter_test_harness PUBLIC
    csv_sorter::support
)

# POSIX.1-2008 for fileno() under strict C17.
target_compile_definitions(csv_sorter_test_harness PRIVATE
    _POSIX_C_SOURCE=200809L
)

csv_sorter_set_warnings(csv_sorter_test_harness)

foreach(suite csv_reader csv_table)
    add_executable(${suite}_tests ${suite}_tests.c)

    target_link_libraries(${suite}_tests PRIVATE
        csv_sorter::table
        csv_sorter_test_harness
    )

    csv_sorter_set_warnings(${suite}_tests)

    add_test(NAME "unit/${suite}" COMMAND ${suite}_tests)
endforeach()

#
# Application tests: run simpleCSVsorter as the assignment does
# (simpleCSVsorter -c <column> < file.csv), on the inputs in data/.
#

set(csv_sorter_data_dir "${PROJECT_SOURCE_DIR}/data")

# Each success must match its expected file in data/expected/ byte for byte.
# Fields: test name | input, under data/ | column | expected output
set(csv_sorter_successes
    "food.csv by food (text)|food.csv|food|expected/food-sorted-food.csv"
    "food.csv by calories (numbers)|food.csv|calories|expected/food-sorted-calories.csv"
    "noble_gases.csv by chemical_symbol (text)|sanity/noble_gases.csv|chemical_symbol|expected/noble_gases-sorted-chemical_symbol.csv"
    "noble_gases.csv by atomic_mass (numbers)|sanity/noble_gases.csv|atomic_mass|expected/noble_gases-sorted-atomic_mass.csv"
    "no_tokens.csv by its only column|sanity/no_tokens.csv|Notokenstofind|expected/no_tokens-sorted-Notokenstofind.csv"
)

foreach(success IN LISTS csv_sorter_successes)
    string(REPLACE "|" ";" success "${success}")
    list(GET success 0 name)
    list(GET success 1 input)
    list(GET success 2 column)
    list(GET success 3 expected)

    add_test(NAME "app/sorts ${name}"
        COMMAND sh -c "\"$0\" -c \"$1\" < \"$2\" | cmp - \"$3\""
            "$<TARGET_FILE:simple_csv_sorter>"
            "${column}"
            "${csv_sorter_data_dir}/${input}"
            "${csv_sorter_data_dir}/${expected}"
    )
endforeach()

# Real data sets: every record comes out, and the sort column is in order.
# Fields: test name | input, under data/ | column | sort(1) key options
set(csv_sorter_data_sets
    "100 sales records by Country|benchmark/100-Sales-Records.csv|Country|-t, -k2,2"
    "10000 sales records by Total Profit|benchmark/10000-Sales-Records.csv|Total Profit|-t, -k14,14g"
    "COVID-19 deaths by state|benchmark/us-covid19-deaths-over-time.csv|state|-t, -k2,2"
)

foreach(data_set IN LISTS csv_sorter_data_sets)
    string(REPLACE "|" ";" data_set "${data_set}")
    list(GET data_set 0 name)
    list(GET data_set 1 input)
    list(GET data_set 2 column)
    list(GET data_set 3 sort_key)

    # sort -c checks order without sorting; LC_ALL=C compares bytes, as the
    # sorter does. None of these files quote a field, so splitting on commas
    # is exact.
    add_test(NAME "app/sorts ${name}"
        COMMAND sh -c "\"$0\" -c \"$1\" < \"$2\" > sorted.csv \
            && test \"$(wc -l < sorted.csv)\" -eq \"$(wc -l < \"$2\")\" \
            && tail -n +2 sorted.csv | LC_ALL=C sort -c -s $3"
            "$<TARGET_FILE:simple_csv_sorter>"
            "${column}"
            "${csv_sorter_data_dir}/${input}"
            "${sort_key}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )
endforeach()

# Each failure must exit nonzero, print to stderr, and write nothing to stdout.
# Fields: test name | input, under data/ | arguments
set(csv_sorter_failures
    "missing -c|food.csv|"
    "missing column name|food.csv|-c"
    "unknown flag|food.csv|-d food"
    "unknown column|food.csv|-c price"
    "a column name in the wrong case|sanity/no_tokens.csv|-c notokenstofind"
    "an empty file|sanity/empty.csv|-c food"
    "records with too few fields|sanity/too_many_cols.csv|-c first"
)

foreach(failure IN LISTS csv_sorter_failures)
    string(REPLACE "|" ";" failure "${failure}")
    list(GET failure 0 name)
    list(GET failure 1 input)
    list(GET failure 2 arguments)

    add_test(NAME "app/fails on ${name}"
        COMMAND sh -c "out=$(\"$0\" ${arguments} < \"$1\" 2>err) && exit 1; test -z \"$out\" && test -s err"
            "$<TARGET_FILE:simple_csv_sorter>"
            "${csv_sorter_data_dir}/${input}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )
endforeach()
