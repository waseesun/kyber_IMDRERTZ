/*
 * Dual-Rail Word Partial Product
 */
#include <stdint.h>
#include <stddef.h>
#include "drtz_txn.h"
#include "dr_uns_partial_prod.h"

/*
 * Initialize a partial-product matrix.
 *
 * The caller provides a two-dimensional array.
 * Make sure columns are greater than zero.
 *
 * Every cell is initialized to a committed logical zero:
 *     rail0 = 0
 *     rail1 = 1
 *     phase = DRTZ_PHASE_VALID
 *
 * Returns:
 *     1U on success.
 *     0U on invalid arguments.
 */
uint8_t dr_uns_partial_prod_matrix_init(
    struct dr_uns_partial_prod_matrix *matrix,
    size_t rows,
    size_t columns,
    struct drtz_node storage[rows][columns]
)
{
    if (matrix == NULL || storage == NULL) {
        return 0U;
    }

    /*
     * Validate matrix dimensions.
     */
    if ((rows == 0U) ||
        (columns == 0U) ||
        (rows > DR_WORD_MAX_WIDTH) ||
        (columns > DR_WORD_MAX_WIDTH)) {
        return 0U;
    }

    /*
     * Initialize matrix descriptor.
     */
    matrix->matrix_cells = storage;
    matrix->rows = rows;
    matrix->columns = columns;

    /*
     * Initialize every matrix cell to logical zero node.
     */
    for (size_t i = 0U; i < rows; i++) {
        for (size_t j = 0U; j < columns; j++) {
            drtz_node_init_zero(&storage[i][j]);
        }
    }

    return 1U;
}

/*
 * Generate all encoded partial products.
 *
 * Inputs:
 *     a             - First operand.
 *     b             - Second operand.
 *     matrix        - Output matrix descriptor.
 *     storage       - Caller-provided storage for matrix cells.
 *
 * Output:
 *     matrix->matrix_cells = storage
 *     matrix->rows         = a->width
 *     matrix->columns      = b->width
 *
 * Each partial product is generated using the existing
 * RTZ DAND transaction.
 *
 * Returns:
 *     1U on complete success.
 *     0U on validation or transaction failure.
 */
uint8_t dr_uns_partial_prod_generate(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_uns_partial_prod_matrix *matrix
)
{
    /* Validate mandatory pointers. */
    if (a == NULL || b == NULL || matrix == NULL) {
        return 0U;
    }

    if (dr_word_is_valid(a) != 1U ||
        dr_word_is_valid(b) != 1U) {
        return 0U;
    }

    /*
     * Signed multiplication requires the separately 
     * specified Baugh-Wooley construction.
     */
    if (a->signedness != DR_WORD_UNSIGNED ||
        b->signedness != DR_WORD_UNSIGNED) {
        return 0U;
    }

    if (matrix->rows != a->width ||
        matrix->columns != b->width) {
        return 0U;
    }

    if (matrix->matrix_cells == NULL ||
        matrix->rows == 0U ||
        matrix->columns == 0U) {
        return 0U;
    }

    /*
     * Recover the caller-owned 2D array.
     * Each row contains b->width RTZ nodes.
     */
    struct drtz_node (*matrix_cells)[matrix->columns] = matrix->matrix_cells;

    /* Initialize sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize reusable transaction metadata. */
    struct drtz_txn txn = {0};

    /*
     * Generate partial products: P[i][j] = DAND(A[i], B[j])
     */
    for (size_t i = 0U; i < a->width; i++) {
        for (size_t j = 0U; j < b->width; j++) {
            success = drtz_dand_dor_txn(
                &txn,
                &a->bits[i],
                &b->bits[j],
                &matrix_cells[i][j],
                DRTZ_GATE_AND
            );

            error |= (uint8_t)(success ^ 1U);
        }
    }

    return (uint8_t)(error == 0U);
}