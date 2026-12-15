#
# Table: a CSV held in memory, and the mergesort that orders its rows.
#

add_library(csv_sorter_table STATIC
    src/csv_table.c
    src/mergesort.c
)

target_sources(csv_sorter_table PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
    FILES
        include/csv_sorter/csv_table.h
        include/csv_sorter/mergesort.h
)

target_link_libraries(csv_sorter_table PUBLIC
    csv_sorter::csv
    csv_sorter::support
)

# POSIX.1-2008 for strnlen() under strict C17.
target_compile_definitions(csv_sorter_table PRIVATE
    _POSIX_C_SOURCE=200809L
)

add_library(csv_sorter::table ALIAS csv_sorter_table)

csv_sorter_set_warnings(csv_sorter_table)
