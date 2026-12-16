///
/// \file       test_harness.h
/// \brief      A minimal unit-test harness: test tables, CHECK, and REQUIRE.
///
/// \details    Each test executable lists its test cases in a table and
///             passes it to test_main(). CHECK() records a failure and
///             carries on; REQUIRE() records a failure and abandons the test
///             case. test_context() attaches a note, such as the chunk size
///             in use, to every failure that follows in the same test case.
///
///             Usage: <tests> [--list] [substring]
///
///             With a substring, only test cases whose names contain it run.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#ifndef CSV_SORTER_TESTS_TEST_HARNESS_H
#define CSV_SORTER_TESTS_TEST_HARNESS_H

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

///
/// \brief      One test case: a name and the function that runs it.
///
typedef struct test_case {
    const char *name;  ///< What the case checks, as a sentence.
    void (*run)(void); ///< Runs the case.
} test_case;

///
/// \brief      Run the test cases selected on the command line.
///
/// \param      argc        Number of command-line arguments.
/// \param      argv        Command-line arguments: an optional --list, and
///                         an optional substring of the names to run.
/// \param      cases       Test cases.
/// \param      count       Number of test cases.
///
/// \return     EXIT_SUCCESS if every selected case passed (and at least one
///             was selected); EXIT_FAILURE otherwise.
///
int test_main(int argc, const char *argv[], const test_case *cases, size_t count);

///
/// \brief      Record the outcome of a check. Use CHECK() rather than calling this.
///
/// \param      passed      Whether the check passed.
/// \param      expression  The checked expression, as text.
/// \param      file        Source file of the check.
/// \param      line        Source line of the check.
///
/// \return     passed.
///
bool test_check(bool passed, const char *expression, const char *file, int line);

///
/// \brief      Compare text with what was expected. Use CHECK_TEXT() rather than calling this.
///
/// \param      actual          The text produced; may be NULL if actual_length is 0.
/// \param      actual_length   Its length in bytes.
/// \param      expected        The text expected, NUL-terminated.
/// \param      expression      The checked expression, as text.
/// \param      file            Source file of the check.
/// \param      line            Source line of the check.
///
/// \return     Whether the texts are equal.
///
bool test_check_text(const char *actual, size_t actual_length, const char *expected,
                     const char *expression, const char *file, int line);

///
/// \brief      Describe what the current test case is doing, for failure messages.
///
/// \details    The note lasts until the next call or the end of the test case.
///
/// \param      format      printf-style format.
/// \param      ...         Values to format.
///
void test_context(const char *format, ...) __attribute__((format(printf, 1, 2)));

///
/// \brief      Abandon the current test case. Use REQUIRE() rather than calling this.
///
_Noreturn void test_abort(void);

/// Check a condition; on failure, report it and carry on.
#define CHECK(condition) test_check((condition), #condition, __FILE__, __LINE__)

/// Check a condition; on failure, report it and abandon the test case. The
/// condition is tested here, not in test_check(), so static analyzers see
/// that the code after a REQUIRE() runs only when it holds.
#define REQUIRE(condition)                                                                         \
    do {                                                                                           \
        if (!(condition)) {                                                                        \
            test_check(false, #condition, __FILE__, __LINE__);                                     \
            test_abort();                                                                          \
        }                                                                                          \
    } while (0)

/// Check that `length` bytes at `text` equal the C string `expected`.
#define CHECK_TEXT(text, length, expected)                                                         \
    test_check_text((text), (length), (expected), #text " == " #expected, __FILE__, __LINE__)

#endif // CSV_SORTER_TESTS_TEST_HARNESS_H
