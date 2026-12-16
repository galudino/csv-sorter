#
# Examples: small programs that show each component's API. They are built
# and run by ctest, so they can't go stale, and the Doxygen reference shows
# their source.
#

foreach(example
    custom_dialect
    read_records
    sort_file
    text_buffer_basics
)
    add_executable(${example} ${example}.c)

    target_link_libraries(${example} PRIVATE
        csv_sorter::table
    )

    # POSIX.1-2008 for open(2), pipe(2), and friends under strict C17.
    target_compile_definitions(${example} PRIVATE
        _POSIX_C_SOURCE=200809L
    )

    csv_sorter_set_warnings(${example})
endforeach()

if(CSV_SORTER_BUILD_TESTS)
    set(csv_sorter_data_dir "${PROJECT_SOURCE_DIR}/data")

    add_test(NAME "examples/custom_dialect" COMMAND custom_dialect)
    set_tests_properties("examples/custom_dialect" PROPERTIES
        PASS_REGULAR_EXPRESSION "Brie; aged \\| 12,50 \\| C:\\\\cheese\\\\brie.txt"
    )

    add_test(NAME "examples/read_records" COMMAND read_records "${csv_sorter_data_dir}/food.csv" 3)
    set_tests_properties("examples/read_records" PROPERTIES
        PASS_REGULAR_EXPRESSION "line 4, 3 fields: \\[celery\\] \\[-10\\] \\[0\\]"
    )

    # Sorts a copy in the build tree, so the output lands there too.
    configure_file("${csv_sorter_data_dir}/food.csv" "${CMAKE_CURRENT_BINARY_DIR}/food.csv" COPYONLY)
    add_test(NAME "examples/sort_file"
        COMMAND sh -c "\"$0\" food.csv calories && cmp food-sorted-calories.csv \"$1\""
            "$<TARGET_FILE:sort_file>"
            "${csv_sorter_data_dir}/expected/food-sorted-calories.csv"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    )

    add_test(NAME "examples/text_buffer_basics" COMMAND text_buffer_basics)
    set_tests_properties("examples/text_buffer_basics" PROPERTIES
        PASS_REGULAR_EXPRESSION "\"celery,pie,soup\": length 15"
    )
endif()
