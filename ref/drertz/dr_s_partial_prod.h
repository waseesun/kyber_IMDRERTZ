#ifndef DR_S_PARTIAL_PROD_H
#define DR_S_PARTIAL_PROD_H

#include <stddef.h>
#include <stdint.h>
#include "word.h"
#include "drtz_node.h"

/*
 * Signed Baugh-Wooley partial-product matrix.
 *
 * Represents the partial products generated from two signed operands.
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
 * For signed Baugh-Wooley multiplication:
 *     - Exactly-one-sign-bit partial products are complemented.
 *     - The sign-bit-by-sign-bit partial product is not complemented.
 *
 * The public Baugh-Wooley correction constant is stored in
 * correction_constant for the later correction stage.
 *
 * The caller owns the matrix storage.
 */
struct dr_s_partial_prod_matrix {
    void *matrix_cells;
    size_t rows;
    size_t columns;
    uint64_t correction_constant;
};


uint8_t dr_s_partial_prod_matrix_init(
    struct dr_s_partial_prod_matrix *matrix,
    size_t rows,
    size_t columns,
    struct drtz_node storage[rows][columns]
);

uint8_t dr_s_partial_prod_generate(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_s_partial_prod_matrix *matrix
);

#endif