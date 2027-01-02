/*
 * Dual-Rail Word Full Multiplication
 */
#include <stdint.h>
#include <stddef.h>
#include "drtz_node.h"
#include "drtz_txn.h"
#include "word.h"
#include "dr_parallel_prefix.h"
#include "dr_s_partial_prod.h"
#include "dr_uns_partial_prod.h"
#include "dr_column_rep.h"
#include "dr_compressor.h"
#include "dr_mul.h"

/*
 * Validate that the product's declared range covers
 * every possible product of the operand ranges.
 */
static uint8_t dr_mul_product_range_valid(
    const struct dr_word *a,
    const struct dr_word *b,
    const struct dr_word *product
)
{
    int64_t values[4];
    int64_t minimum;
    int64_t maximum;

    values[0] = a->range.min * b->range.min;
    values[1] = a->range.min * b->range.max;
    values[2] = a->range.max * b->range.min;
    values[3] = a->range.max * b->range.max;

    minimum = values[0];
    maximum = values[0];

    for (size_t i = 1U; i < 4U; i++) {

        if (values[i] < minimum) {
            minimum = values[i];
        }

        if (values[i] > maximum) {
            maximum = values[i];
        }
    }

    if (product->range.min > minimum) {
        return 0U;
    }

    if (product->range.max < maximum) {
        return 0U;
    }

    return 1U;
}

/*
 * Encoded word multiplication.
 *
 * Computes the full-precision product:
 *
 *     product = a * b
 *
 * Required product width:
 *
 *     a->width + b->width
 *
 * The result uses the existing dr_word representation.
 *
 * Both operands must have matching signedness.
 * Mixed-signedness multiplication is rejected.
 *
 * The output must have sufficient width to hold the
 * complete product and must not alias either input.
 *
 * Returns:
 *     1U on success.
 *     0U on invalid arguments or transaction failure.
 */
uint8_t dr_mul(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *product
)
{
    /* Validate mandatory pointers. */
    if (a == NULL || b == NULL || product == NULL) {
        return 0U;
    }

    if (dr_word_is_valid(a) != 1U ||
        dr_word_is_valid(b) != 1U ||
        dr_word_is_valid(product) != 1U) {
        return 0U;
    }

    if (a->signedness != b->signedness ||
        product->signedness != a->signedness) {
        return 0U;
    }

    /*
     * Reject before addition if the required width
     * would exceed the supported maximum.
     */
    if (a->width > (DR_WORD_MAX_WIDTH - b->width)) {
        return 0U;
    }

    if (product->width != (a->width + b->width)) {
        return 0U;
    }

    if (dr_mul_product_range_valid(a, b, product) != 1U) {
        return 0U;
    }

    /* Initialize sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize partial-product matrix & storage. */
    struct drtz_node pp_storage[a->width][b->width];

    struct dr_uns_partial_prod_matrix uns_matrix = {0};
    struct dr_s_partial_prod_matrix signed_matrix = {0};

    uint64_t correction_constant = 0U;

    /* Initialize the column representation. */
    struct dr_column_rep col_rep = {0};

    /* Initialize row, col and count. */
    size_t matrix_row = a->width + b->width;
    size_t matrix_column = (a->width < b->width ? a->width : b->width) + 1U;
    size_t count[matrix_row];

    /* Initialize column representation matrix. */
    struct drtz_node col_rep_matrix[matrix_row][matrix_column];

    if (dr_column_rep_init(
            &col_rep,
            matrix_row,
            matrix_column,
            col_rep_matrix,
            count
        ) != 1U) {
        return 0U;
    }

    /* Initialize the two compressed row words for Kogge-Stone adder. */
    struct dr_word row_a = {0};
    struct dr_word row_b = {0};

    struct drtz_node row_a_storage[product->width];
    struct drtz_node row_b_storage[product->width];

    int64_t row_min;
    int64_t row_max;

    if (product->signedness == DR_WORD_SIGNED) {
        row_min = -(INT64_C(1) << (product->width - 1U));
        row_max = (INT64_C(1) << (product->width - 1U)) - 1;
    } else {
        row_min = 0;
        row_max = (INT64_C(1) << product->width) - 1;
    }

    if (dr_word_init(
            &row_a,
            row_a_storage,
            product->width,
            product->signedness,
            row_min,
            row_max
        ) != 1U) {
        return 0U;
    }

    if (dr_word_init(
            &row_b,
            row_b_storage,
            product->width,
            product->signedness,
            row_min,
            row_max
        ) != 1U) {
        return 0U;
    }

    /* Generate partial products according to operand signedness. */
    if (a->signedness == DR_WORD_UNSIGNED) {
        if (dr_uns_partial_prod_matrix_init(
                &uns_matrix,
                a->width,
                b->width,
                pp_storage
            ) != 1U) {
            return 0U;
        }

        success = dr_uns_partial_prod_generate(
            a,
            b,
            &uns_matrix
        );
        error |= (uint8_t)(success ^ 1U);
    } else {
        if (dr_s_partial_prod_matrix_init(
                &signed_matrix,
                a->width,
                b->width,
                pp_storage
            ) != 1U) {
            return 0U;
        }

        success = dr_s_partial_prod_generate(
            a,
            b,
            &signed_matrix
        );
        error |= (uint8_t)(success ^ 1U);

        correction_constant = signed_matrix.correction_constant;
    }

    /* Append each partial product to its arithmetic-weight column. */
    for (size_t i = 0U; i < a->width; i++) {
        for (size_t j = 0U; j < b->width; j++) {
            success = dr_column_rep_append(
                &col_rep,
                i + j,
                &pp_storage[i][j]
            );
            error |= (uint8_t)(success ^ 1U);
        }
    }

    /* Insert the signed Baugh-Wooley correction bits. */
    if (a->signedness == DR_WORD_SIGNED) {
        struct drtz_node correction_one;
        drtz_node_init_one(&correction_one);

        /* Insert each set correction bit into its weighted column. */
        for (size_t i = 0U; i < product->width; i++) {
            if (((correction_constant >> i) & UINT64_C(1)) != 0U) {
                success = dr_column_rep_append(
                    &col_rep,
                    i,
                    &correction_one
                );
                error |= (uint8_t)(success ^ 1U);
            }
        }
    }

    /* Compress the partial-product columns using Dadda reduction. */
    success = dr_compressor(&col_rep);
    error |= (uint8_t)(success ^ 1U);

    /* Extract the compressed matrix into two words */
    for (size_t i = 0U; i < product->width; i++) {
        if (col_rep.count[i] > 2U) {
            return 0U;
        }

        if (col_rep.count[i] >= 1U) {
            success = dr_column_rep_get(
                &col_rep,
                i,
                0U,
                &row_a.bits[i]
            );
            error |= (uint8_t)(success ^ 1U);
        }

        if (col_rep.count[i] == 2U) {
            success = dr_column_rep_get(
                &col_rep,
                i,
                1U,
                &row_b.bits[i]
            );
            error |= (uint8_t)(success ^ 1U);
        }
    }

    /* Initialize carry-in and carry-out nodes. */
    struct drtz_node carry_in;
    struct drtz_node carry_out;

    drtz_node_init_zero(&carry_in);
    drtz_node_init_zero(&carry_out);

    /* Add the two compressed rows using Kogge-Stone. */
    success = dr_parallel_prefix(
        &row_a,
        &row_b,
        product,
        &carry_in,
        &carry_out
    );
    error |= (uint8_t)(success ^ 1U);
    
    /* Full-precision multiplication must not produce a final carry. */
    if (product->signedness == DR_WORD_UNSIGNED &&
        (drtz_node_is_valid(&carry_out) != 1U ||
        carry_out.rail0 != 0U ||
        carry_out.rail1 != 1U)) {
        error |= 1U;
    }

    return (uint8_t)(error == 0U);
}