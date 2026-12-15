#
# Support: status codes and growable byte buffers.
#

add_library(csv_sorter_support STATIC
    src/status_code.c
    src/text_buffer.c
)

target_sources(csv_sorter_support PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
    FILES
        include/csv_sorter/status_code.h
        include/csv_sorter/text_buffer.h
)

target_compile_features(csv_sorter_support PUBLIC
    c_std_17
)

add_library(csv_sorter::support ALIAS csv_sorter_support)

csv_sorter_set_warnings(csv_sorter_support)
