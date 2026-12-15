#
# Application executable, named as the assignment runs it:
# cat input.csv | ./simpleCSVsorter -c movie_title
#

add_executable(simple_csv_sorter
    main.c
)

set_target_properties(simple_csv_sorter PROPERTIES
    OUTPUT_NAME simpleCSVsorter
)

target_link_libraries(simple_csv_sorter PRIVATE
    csv_sorter::table
)

# POSIX.1-2008 for STDIN_FILENO under strict C17.
target_compile_definitions(simple_csv_sorter PRIVATE
    _POSIX_C_SOURCE=200809L
)

csv_sorter_set_warnings(simple_csv_sorter)
