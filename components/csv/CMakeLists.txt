#
# CSV: a record-at-a-time tokenizer over a file descriptor.
#

add_library(csv_sorter_csv STATIC
    src/csv_reader.c
)

target_sources(csv_sorter_csv PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
    FILES
        include/csv_sorter/csv_reader.h
)

target_link_libraries(csv_sorter_csv PUBLIC
    csv_sorter::support
)

# POSIX.1-2008 for read(2) and ssize_t under strict C17.
target_compile_definitions(csv_sorter_csv PRIVATE
    _POSIX_C_SOURCE=200809L
)

add_library(csv_sorter::csv ALIAS csv_sorter_csv)

csv_sorter_set_warnings(csv_sorter_csv)
