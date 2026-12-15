cmake_minimum_required(VERSION 3.25)

project(
    csv_sorter
    VERSION 1.0.0
    DESCRIPTION "Sorts a CSV from standard input by one column"
    LANGUAGES C CXX
)

#------------------------------------------------------------------------------
# Project options
#------------------------------------------------------------------------------

option(CSV_SORTER_BUILD_TESTS "Build unit tests" ${PROJECT_IS_TOP_LEVEL})

# Put every executable in <build dir>/bin.
if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()

#------------------------------------------------------------------------------
# Language standards
#------------------------------------------------------------------------------

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# C++ is for the tests only.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include("${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake")

#------------------------------------------------------------------------------
# Components
#------------------------------------------------------------------------------

add_subdirectory(components/support)
add_subdirectory(components/csv)
add_subdirectory(components/table)

#------------------------------------------------------------------------------
# Command-line executable
#------------------------------------------------------------------------------

add_subdirectory(app)

#------------------------------------------------------------------------------
# Tests
#------------------------------------------------------------------------------

if(CSV_SORTER_BUILD_TESTS)
    # enable_testing() rather than include(CTest): CTest adds dozens of
    # dashboard targets that clutter the CMake Tools target picker.
    enable_testing()
    add_subdirectory(tests)
endif()
