///
/// \file       test_harness.c
/// \brief      A minimal unit-test harness: test tables, CHECK, and REQUIRE.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include "test_harness.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Where test_abort() returns to: the start of the running test case.
static jmp_buf abort_point;

/// Number of failed checks in the running test case.
static size_t failures;

/// Note set by test_context(), printed with each failure.
static char context[256];

///
/// \brief      Print bytes with C escapes, so line breaks and tabs show.
///
/// \param      text        Bytes to print; may be NULL if length is 0.
/// \param      length      Number of bytes.
///
static void print_escaped(const char *text, size_t length) {
    fputc('"', stderr);
    for (size_t i = 0; i < length; ++i) {
        const unsigned char byte = (unsigned char)text[i];
        switch (byte) {
        case '\n':
            fputs("\\n", stderr);
            break;
        case '\r':
            fputs("\\r", stderr);
            break;
        case '\t':
            fputs("\\t", stderr);
            break;
        case '"':
            fputs("\\\"", stderr);
            break;
        case '\\':
            fputs("\\\\", stderr);
            break;
        default:
            if (byte < 0x20 || byte >= 0x7F) {
                fprintf(stderr, "\\x%02X", byte);
            } else {
                fputc(byte, stderr);
            }
            break;
        }
    }
    fputc('"', stderr);
}

///
/// \brief      Report one failed check.
///
/// \param      expression  The checked expression, as text.
/// \param      file        Source file of the check.
/// \param      line        Source line of the check.
///
static void report_failure(const char *expression, const char *file, int line) {
    ++failures;
    fprintf(stderr, "%s:%d: FAILED: %s\n", file, line, expression);
    if (context[0] != '\0') {
        fprintf(stderr, "    with %s\n", context);
    }
}

bool test_check(bool passed, const char *expression, const char *file, int line) {
    if (!passed) {
        report_failure(expression, file, line);
    }
    return passed;
}

bool test_check_text(const char *actual, size_t actual_length, const char *expected,
                     const char *expression, const char *file, int line) {
    const size_t expected_length = strlen(expected);
    const bool passed = actual_length == expected_length &&
                        (actual_length == 0 || memcmp(actual, expected, actual_length) == 0);

    if (!passed) {
        report_failure(expression, file, line);
        fputs("    actual:   ", stderr);
        print_escaped(actual, actual_length);
        fputs("\n    expected: ", stderr);
        print_escaped(expected, expected_length);
        fputc('\n', stderr);
    }
    return passed;
}

void test_context(const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    (void)vsnprintf(context, sizeof(context), format, arguments);
    va_end(arguments);
}

_Noreturn void test_abort(void) { longjmp(abort_point, 1); }

int test_main(int argc, const char *argv[], const test_case *cases, size_t count) {
    const char *filter = NULL;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--list") == 0) {
            for (size_t j = 0; j < count; ++j) {
                printf("%s\n", cases[j].name);
            }
            return EXIT_SUCCESS;
        }
        filter = argv[i];
    }

    size_t ran = 0;
    size_t failed = 0;

    for (size_t i = 0; i < count; ++i) {
        if (filter != NULL && strstr(cases[i].name, filter) == NULL) {
            continue;
        }

        ++ran;
        failures = 0;
        context[0] = '\0';

        // A REQUIRE() that fails jumps back here, with failures already counted.
        if (setjmp(abort_point) == 0) {
            cases[i].run();
        }

        if (failures > 0) {
            ++failed;
        }
        printf("[%s] %s\n", failures == 0 ? "PASS" : "FAIL", cases[i].name);
    }

    printf("\n%zu test cases: %zu passed, %zu failed\n", ran, ran - failed, failed);

    if (ran == 0) {
        fprintf(stderr, "No test case matches \"%s\"\n", filter);
        return EXIT_FAILURE;
    }
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
