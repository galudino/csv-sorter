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
option(CSV_SORTER_BUILD_EXAMPLES "Build the examples in examples/" ${PROJECT_IS_TOP_LEVEL})
option(CSV_SORTER_BUILD_DOCS "Add a Doxygen 'docs' target" ${PROJECT_IS_TOP_LEVEL})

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

# enable_testing() rather than include(CTest): CTest adds dozens of dashboard
# targets that clutter the CMake Tools target picker. It comes before any
# add_subdirectory(), since examples/ registers tests too.
if(CSV_SORTER_BUILD_TESTS)
    enable_testing()
endif()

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
# Examples
#------------------------------------------------------------------------------

if(CSV_SORTER_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

#------------------------------------------------------------------------------
# Tests
#------------------------------------------------------------------------------

if(CSV_SORTER_BUILD_TESTS)
    add_subdirectory(tests)
endif()

#------------------------------------------------------------------------------
# Documentation
#------------------------------------------------------------------------------

if(CSV_SORTER_BUILD_DOCS)
    find_package(Doxygen QUIET)

    if(DOXYGEN_FOUND)
        set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/docs")

        configure_file(
            "${PROJECT_SOURCE_DIR}/docs/Doxyfile.in"
            "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
            @ONLY
        )

        # The HTML lands in <build dir>/docs/html; open index.html there.
        add_custom_target(docs
            COMMAND "${DOXYGEN_EXECUTABLE}" "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
            COMMENT "Generating Doxygen documentation in ${DOXYGEN_OUTPUT_DIRECTORY}/html"
            VERBATIM
        )
    else()
        message(STATUS "Doxygen not found; documentation disabled")
    endif()
endif()
