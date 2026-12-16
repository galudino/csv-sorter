///
/// \file       test_files.h
/// \brief      Temporary files for feeding the reader and capturing output.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#ifndef CSV_SORTER_TESTS_TEST_FILES_H
#define CSV_SORTER_TESTS_TEST_FILES_H

#include <csv_sorter/text_buffer.h>

#include <stddef.h>
#include <stdio.h>

///
/// \brief      An anonymous temporary file, deleted when closed.
///
typedef struct temporary_file {
    FILE *stream; ///< The open file.
} temporary_file;

///
/// \brief      Create a file holding some text, positioned at its start.
///
/// \details    Abandons the test case (as REQUIRE() does) if the file can't
///             be created or written.
///
/// \param      self        File to create.
/// \param      contents    Text to write; may be NULL if length is 0.
/// \param      length      Number of bytes to write.
///
void temporary_file_init(temporary_file *self, const char *contents, size_t length);

///
/// \brief      Close and delete a file.
///
/// \param      self        File to close.
///
void temporary_file_deinit(temporary_file *self);

///
/// \brief      Get a file's descriptor.
///
/// \param      self        File.
///
/// \return     Its descriptor, for csv_reader_init().
///
int temporary_file_descriptor(const temporary_file *self);

///
/// \brief      Read a whole file.
///
/// \param      self        File to read.
/// \param      contents    Initialized buffer that receives the file's bytes,
///                         replacing what it held.
///
void temporary_file_contents(const temporary_file *self, text_buffer *contents);

#endif // CSV_SORTER_TESTS_TEST_FILES_H
