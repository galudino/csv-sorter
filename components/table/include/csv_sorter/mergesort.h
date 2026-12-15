///
/// \file       mergesort.h
/// \ingroup    table
/// \brief      Stable mergesort of CSV rows by their sort keys.
///
/// \author     Gemuele (Gem) Aludino
/// \date       2026-12-15
///

#ifndef CSV_SORTER_MERGESORT_H
#define CSV_SORTER_MERGESORT_H

#include <csv_sorter/csv_table.h>
#include <csv_sorter/status_code.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// \addtogroup table
/// @{

///
/// \brief      Sort rows by their keys, ascending and stable.
///
/// \details    Rows with empty keys come first. Others compare by number or
///             by strcmp() order, as kind says. Rows with equal keys keep
///             their order.
///
/// \param      rows        Rows to sort.
/// \param      count       Number of rows.
/// \param      text        Text the rows' key offsets refer to.
/// \param      kind        How keys compare.
///
/// \return     STATUS_OK or STATUS_OUT_OF_MEMORY; on failure, the rows are
///             unchanged.
///
status_code csv_rows_mergesort(csv_row *rows, size_t count, const char *text, csv_key_kind kind);

/// @}

#ifdef __cplusplus
}
#endif

#endif // CSV_SORTER_MERGESORT_H
