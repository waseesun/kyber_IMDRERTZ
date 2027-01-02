/*
 * Dual-Rail Word Partial Product (Baugh-Wooley)
 */
#include <stddef.h>
#include <stdint.h>
#include "drtz_txn.h"
#include "dr_s_partial_prod.h"

/*
 * Calculate the public Baugh-Wooley correction constant.
 *
 * K_BW = 2^(m+n-1) + 2^(n-1) + 2^(m-1)
 *
 * The supported operand widths are 1 through DR_WORD_MAX_WIDTH.
 */
static uint64_t dr_s_bw_correct_const(
    size_t rows,
    size_t columns
)
{
    size_t highest_bit = rows + columns - 1U;

    return (UINT64_C(1) << highest_bit)
         + (UINT64_C(1) << (columns - 1U))
         + (UINT64_C(1) << (rows - 1U));
}

/*
 * Initialize a partial-product matrix.
 *
 * The caller provides a two-dimensional array.
 * Make sure rows and columns are greater than zero.
 *
 * Every cell is initialized to a committed logical zero:
 *     rail0 = 0
 *     rail1 = 1
 *     phase = DRTZ_PHASE_VALID
 *
 * The matrix descriptor is initialized with the supplied storage
 * and dimensions.
 *
 * Returns:
 *     1U on success.
 *     0U on invalid arguments.
 */
uint8_t dr_s_partial_prod_matrix_init(
    struct dr_s_partial_prod_matrix *matrix,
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
    if (rows == 0U || columns == 0U ||
        rows > DR_WORD_MAX_WIDTH ||
        columns > DR_WORD_MAX_WIDTH) {
        return 0U;
    }

    /*
     * Initialize matrix descriptor.
     */
    matrix->matrix_cells = storage;
    matrix->rows = rows;
    matrix->columns = columns;

    /*
     * Calculate the public Baugh-Wooley correction constant.
     */
    matrix->correction_constant = dr_s_bw_correct_const(rows, columns);

    /*
     * Initialize every matrix element as a committed logical zero.
     */
    for (size_t i = 0U; i < rows; i++) {
        for (size_t j = 0U; j < columns; j++) {
            drtz_node_init_zero(&storage[i][j]);
        }
    }

    return 1U;
}

/*
 * Generate all encoded signed Baugh-Wooley partial products.
 *
 * Inputs:
 *     a             - First signed operand.
 *     b             - Second signed operand.
 *     matrix        - Output matrix descriptor.
 *
 * Output:
 *     matrix->matrix_cells       = caller-provided matrix storage
 *     matrix->rows               = a->width
 *     matrix->columns            = b->width
 *     matrix->correction_constant = Baugh-Wooley correction constant
 *
 * Each partial product is generated using the existing
 * RTZ DAND transaction.
 *
 * Exactly-one-sign-bit partial products are complemented using
 * the existing RTZ DNOT transaction.
 *
 * The sign-bit-by-sign-bit partial product remains uncomplemented.
 *
 * The Baugh-Wooley correction constant is:
 *     2^(m+n-1) + 2^(n-1) + 2^(m-1)
 *
 * Inputs must be valid signed words with committed-valid bit nodes.
 * The caller retains ownership of the matrix storage.
 *
 * A caller must not consume matrix cells unless complete == 1U.
 *
 * Returns:
 *     1U on complete success.
 *     0U on validation or transaction failure.
 */
uint8_t dr_s_partial_prod_generate(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_s_partial_prod_matrix *matrix
)
{
    /*
     * Validate mandatory arguments.
     */
    if (a == NULL || b == NULL || matrix == NULL) {
        return 0U;
    }

    if (dr_word_is_valid(a) != 1U ||
        dr_word_is_valid(b) != 1U) {
        return 0U;
    }

    /*
     * This generator implements signed Baugh-Wooley multiplication.
     */
    if (a->signedness != DR_WORD_SIGNED ||
        b->signedness != DR_WORD_SIGNED) {
        return 0U;
    }

    if (matrix->rows != a->width ||
        matrix->columns != b->width) {
        return 0U;
    }

    if (matrix->matrix_cells == NULL ||
        matrix->rows == 0U ||
        matrix->columns == 0U ||
        matrix->correction_constant == 0U) {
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
     * Generate partial products: P[i][j]
     */
    for (size_t i = 0U; i < matrix->rows; i++) {
        for (size_t j = 0U; j < matrix->columns; j++) {
            /*
             * Check whether one of them is a sign bit
             */
            uint8_t a_sign_bit = (uint8_t)(i == (a->width - 1U));
            uint8_t b_sign_bit = (uint8_t)(j == (b->width - 1U));
            uint8_t complement =(uint8_t)(a_sign_bit ^ b_sign_bit);

            if (complement == 1U) {
                /*
                 * Initialize temporary AND node as logical 0
                 */
                struct drtz_node temp_and;
                drtz_node_init_zero(&temp_and);

                /*
                 * Generate A[i] AND B[j].
                 */
                success = drtz_dand_dor_txn(
                    &txn,
                    &a->bits[i],
                    &b->bits[j],
                    &temp_and,
                    DRTZ_GATE_AND
                );

                error |= (uint8_t)(success ^ 1U);

                /*
                 * P[i][j] = NOT(A[i] AND B[j])
                 */
                success = drtz_dnot_txn(
                    &txn,
                    &temp_and,
                    &matrix_cells[i][j]
                );

                error |= (uint8_t)(success ^ 1U);
            } else {
                /*
                 * P[i][j] = A[i] AND B[j]
                 */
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
    }

    return (uint8_t)(error == 0U);
}