///
/// \file       status_code.c
/// \ingroup    support
/// \brief      Descriptions of status codes.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#include <csv_sorter/status_code.h>

const char *status_code_string(status_code code) {
    switch (code) {
    case STATUS_OK:
        return "success";
    case STATUS_INVALID_ARGUMENT:
        return "invalid argument";
    case STATUS_OUT_OF_MEMORY:
        return "out of memory";
    case STATUS_FILE_ERROR:
        return "file error";
    case STATUS_PARSE_ERROR:
        return "malformed CSV";
    case STATUS_MISSING_HEADER:
        return "no header record";
    case STATUS_COLUMN_NOT_FOUND:
        return "column not found";
    case STATUS_FIELD_COUNT_MISMATCH:
        return "field count differs from the header's";
    case STATUS_RECORD_TOO_LONG:
        return "record too long";
    }

    return "unknown status";
}
