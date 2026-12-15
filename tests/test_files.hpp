///
/// \file       test_files.hpp
/// \brief      Temporary files for feeding the reader and capturing output.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#ifndef CSV_SORTER_TESTS_TEST_FILES_HPP
#define CSV_SORTER_TESTS_TEST_FILES_HPP

#include <doctest/doctest.h>

#include <array>
#include <cstdio>
#include <string>
#include <string_view>

#include <stdio.h> // fileno

///
/// \brief      An anonymous temporary file, deleted when closed.
///
class temporary_file {
public:
    ///
    /// \brief      Create a file holding some text, positioned at its start.
    ///
    /// \param      contents    Text to write.
    ///
    explicit temporary_file(std::string_view contents = {}) : m_file(std::tmpfile()) {
        REQUIRE(m_file != nullptr);
        // An empty view's data() may be null, which fwrite() must not get.
        if (!contents.empty()) {
            REQUIRE(std::fwrite(contents.data(), 1, contents.size(), m_file) == contents.size());
        }
        REQUIRE(std::fflush(m_file) == 0);
        REQUIRE(std::fseek(m_file, 0, SEEK_SET) == 0);
    }

    temporary_file(const temporary_file &) = delete;
    temporary_file &operator=(const temporary_file &) = delete;
    temporary_file(temporary_file &&) = delete;
    temporary_file &operator=(temporary_file &&) = delete;

    ~temporary_file() { std::fclose(m_file); }

    /// \return     The file's stream.
    [[nodiscard]] std::FILE *stream() const { return m_file; }

    /// \return     The file's descriptor.
    [[nodiscard]] int descriptor() const { return fileno(m_file); }

    ///
    /// \brief      Read the whole file.
    ///
    /// \return     Its contents.
    ///
    [[nodiscard]] std::string contents() const {
        REQUIRE(std::fflush(m_file) == 0);
        REQUIRE(std::fseek(m_file, 0, SEEK_SET) == 0);

        std::string result;
        std::array<char, 4096> buffer{};
        std::size_t count = 0;
        while ((count = std::fread(buffer.data(), 1, buffer.size(), m_file)) > 0) {
            result.append(buffer.data(), count);
        }
        return result;
    }

private:
    std::FILE *m_file;
};

#endif // CSV_SORTER_TESTS_TEST_FILES_HPP
