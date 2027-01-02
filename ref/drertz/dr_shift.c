/*
 * Dual-Rail Word Shift operations
 */
#include <stddef.h>
#include <stdint.h>

#include "drtz_txn.h"
#include "dr_shift.h"

/*
 * Validate public shift arguments.
 */
static uint8_t dr_shift_args_valid(
    const struct dr_word *src,
    const struct dr_word *result,
    enum dr_word_signedness signedness
)
{
    if (src == NULL || result == NULL) {
        return 0U;
    }

    if (dr_word_is_valid(src) != 1U ||
        dr_word_is_valid(result) != 1U) {
        return 0U;
    }

    if (signedness != DR_WORD_UNSIGNED &&
        signedness != DR_WORD_SIGNED) {
        return 0U;
    }

    if (src->width != result->width) {
        return 0U;
    }

    if (src->signedness != signedness ||
        result->signedness != signedness) {
        return 0U;
    }

    return 1U;
}

/*
 * Logical left shift.
 */
uint8_t dr_left_shift(
    size_t shift_amount,
    struct dr_word *src,
    struct dr_word *result,
    enum dr_word_signedness signedness
)
{
    /* Validate transaction and mandatory node pointers. */
    if (dr_shift_args_valid(src, result, signedness) != 1U) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /*
     * Initialize node 0
     */
    struct drtz_node zero;
    drtz_node_init_zero(&zero);

    /*
     * Process from MSB to LSB.
     * This also supports in-place shifting.
     */
    for (size_t i = src->width; i-- > 0U;) {
        if (shift_amount < src->width && i >= shift_amount) {
            size_t source_index = i - shift_amount;
            success = drtz_cp_node_txn(
                &txn,
                &src->bits[source_index],
                &result->bits[i]
            );
        } else {
            success = drtz_cp_node_txn(
                &txn,
                &zero,
                &result->bits[i]
            );
        }

        error |= (uint8_t)(success ^ 1U);
    }

    return (uint8_t)(error == 0U);
}

/*
 * Logical or arithmetic right shift.
 */
uint8_t dr_right_shift(
    size_t shift_amount,
    struct dr_word *src,
    struct dr_word *result,
    enum dr_word_signedness signedness
)
{
    /* Validate transaction and mandatory node pointers. */
    if (dr_shift_args_valid(src, result, signedness) != 1U) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /*
     * Initialize node 0
     */
    struct drtz_node fill;
    drtz_node_init_zero(&fill);

    /*
     * Arithmetic right shift:
     * Copy the source sign bit into the fill node.
     */
    if (signedness == DR_WORD_SIGNED) {
        success = drtz_cp_node_txn(
            &txn,
            &src->bits[src->width - 1U],
            &fill
        );
        error |= (uint8_t)(success ^ 1U);
    }

    /*
     * Process from LSB to MSB.
     * This also supports in-place shifting.
     */
    for (size_t i = 0U; i < src->width; i++) {
        if (shift_amount < src->width && i < src->width - shift_amount) {
            size_t source_index = i + shift_amount;

            success = drtz_cp_node_txn(
                &txn,
                &src->bits[source_index],
                &result->bits[i]
            );
        } else {
            success = drtz_cp_node_txn(
                &txn,
                &fill,
                &result->bits[i]
            );
        }

        error |= (uint8_t)(success ^ 1U);
    }

    return (uint8_t)(error == 0U);
}