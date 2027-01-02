#ifndef DR_UNS_PARTIAL_PROD_H
#define DR_UNS_PARTIAL_PROD_H

#include <stddef.h>
#include <stdint.h>
#include "word.h"
#include "drtz_node.h"

/*
 * Partial-product matrix.
 *
 * Represents the partial products generated from two operands.
 *
 * Matrix dimensions:
 *     rows    = width of operand A
 *     columns = width of operand B
 *
 * Each matrix element represents:
 *     matrix_cells[i][j] = A[i] AND B[j]
 *
 * Each element is an RTZ-encoded dual-rail node.
 *
 * Arithmetic weight of each element:
 *     2^(i + j)
 *
 * The matrix is represented as a two-dimensional array:
 *     matrix_cells[rows][columns]
 *
 * The caller owns the matrix storage.
 */
struct dr_uns_partial_prod_matrix {
    void *matrix_cells;
    size_t rows;
    size_t columns;
};

uint8_t dr_uns_partial_prod_matrix_init(
    struct dr_uns_partial_prod_matrix *matrix,
    size_t rows,
    size_t columns,
    struct drtz_node storage[rows][columns]
);

uint8_t dr_uns_partial_prod_generate(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_uns_partial_prod_matrix *matrix
);

#endif