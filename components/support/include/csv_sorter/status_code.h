///
/// \file       status_code.h
/// \ingroup    support
/// \brief      Result codes returned by library functions.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#ifndef CSV_SORTER_STATUS_CODE_H
#define CSV_SORTER_STATUS_CODE_H

#ifdef __cplusplus
extern "C" {
#endif

/// \addtogroup support
/// @{

///
/// \brief      Outcome of a library call that can fail.
///
/// \details    Library functions return a status code instead of exiting,
///             so the caller decides how to report a failure.
///
typedef enum status_code {
    STATUS_OK = 0,               ///< Success.
    STATUS_INVALID_ARGUMENT,     ///< An argument was out of range.
    STATUS_OUT_OF_MEMORY,        ///< An allocation failed.
    STATUS_FILE_ERROR,           ///< A file could not be read or written.
    STATUS_PARSE_ERROR,          ///< The CSV was malformed, such as an enclosure never closed.
    STATUS_MISSING_HEADER,       ///< The CSV has no header record.
    STATUS_COLUMN_NOT_FOUND,     ///< No header field names the sort column.
    STATUS_FIELD_COUNT_MISMATCH, ///< A record's field count differs from the header's.
    STATUS_RECORD_TOO_LONG,      ///< A record is longer than INT_MAX bytes.
} status_code;

///
/// \brief      Describe a status code.
///
/// \param      code        Status code to describe.
///
/// \return     A short, static, human-readable description.
///
const char *status_code_string(status_code code);

/// @}

#ifdef __cplusplus
}
#endif

#endif // CSV_SORTER_STATUS_CODE_H
