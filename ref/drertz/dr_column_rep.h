#ifndef DR_COLUMN_REP_H
#define DR_COLUMN_REP_H

#include <stddef.h>
#include <stdint.h>
#include "drtz_node.h"

/*
 * Multiplication column representation.
 *
 * Each row represents an arithmetic column having
 * the corresponding binary weight.
 *
 * Row k represents: 2^k
 *
 * Each matrix cell stores an RTZ node directly.
 *
 * The matrix storage and count storage are
 * caller-owned.
 */
struct dr_column_rep {
    void *matrix_cells;
    size_t matrix_row;
    size_t matrix_column;
    size_t *count;
};

uint8_t dr_column_rep_init(
    struct dr_column_rep *column_rep,
    size_t matrix_row,
    size_t matrix_column,
    struct drtz_node storage[matrix_row][matrix_column],
    size_t count_storage[matrix_row]
);

uint8_t dr_column_rep_append(
    struct dr_column_rep *column_rep,
    size_t row_idx,
    struct drtz_node *node
);

uint8_t dr_column_rep_get(
    const struct dr_column_rep *column_rep,
    size_t column,
    size_t index,
    struct drtz_node *node
);

#endif