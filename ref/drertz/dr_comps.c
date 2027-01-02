/*
 * Dual-Rail Word Comparison ops
 */
#include <stddef.h>
#include <stdint.h>
#include "drtz_txn.h"
#include "dr_adv_gates.h"
#include "dr_ext_trunc.h"
#include "dr_comps.h"

/*
 * Validate public comparison arguments.
 */
static uint8_t dr_compare_args_valid(
    const struct dr_word *a,
    const struct dr_word *b,
    struct drtz_node *result,
    enum dr_compare_operation operation
)
{
    if (a == NULL || b == NULL || result == NULL) {
        return 0U;
    }

    if (dr_word_is_valid(a) != 1U ||
        dr_word_is_valid(b) != 1U) {
        return 0U;
    }

    /*
     * Mixed signedness is not supported.
     */
    if (a->signedness != b->signedness) {
        return 0U;
    }

    if (operation != DR_COMPARE_EQ &&
        operation != DR_COMPARE_GT &&
        operation != DR_COMPARE_LT &&
        operation != DR_COMPARE_NOT_EQ &&
        operation != DR_COMPARE_GT_EQ &&
        operation != DR_COMPARE_LT_EQ) {
        return 0U;
    }

    return 1U;
}

/*
 * Identify the narrower word and normalize its width.
 */
static uint8_t dr_compare_normalize(
    const struct dr_word *a,
    const struct dr_word *b,
    const struct dr_word **left,
    const struct dr_word **right,
    struct dr_word *new_word,
    struct drtz_node *new_word_bits,
    size_t *width
)
{
    const struct dr_word *narrower = NULL;

    int64_t range_min;
    int64_t range_max;

    if (a->width > b->width) {
        *right = new_word;
        narrower = b;
        range_min = a->range.min;
        range_max = a->range.max;
    } else if (b->width > a->width) {
        *left = new_word;
        narrower = a;
        range_min = b->range.min;
        range_max = b->range.max;
    }

    if (narrower != NULL) {
        if (dr_word_init(
                new_word,
                new_word_bits,
                *width,
                narrower->signedness,
                range_min,
                range_max
            ) != 1U) {
            return 0U;
        }

        uint8_t extend_success;

        if (narrower->signedness == DR_WORD_UNSIGNED) {
            extend_success = dr_zero_extend(narrower, new_word);
        } else {
            extend_success = dr_sign_extend(narrower, new_word);
        }

        if (extend_success != 1U) {
            return 0U;
        }
    }

    return 1U;
}

/*
 * Equality comparison.
 */
static uint8_t dr_compare_equal(
    const struct dr_word *left,
    const struct dr_word *right,
    size_t width,
    struct drtz_txn *txn,
    struct drtz_node *result
)
{
    uint8_t equal = 1U;
    uint8_t success;

    /*
     * Initialize node 0 and 1 for result
     */
    struct drtz_node zero;
    struct drtz_node one;

    drtz_node_init_zero(&zero);
    drtz_node_init_one(&one);

    for (size_t i = width; i-- > 0U;) {
        if (left->bits[i].rail0 != right->bits[i].rail0) {
            equal = 0U;
        }
    }

    if (equal) {
        success = drtz_cp_node_txn(txn, &one, result);
    } else {
        success = drtz_cp_node_txn(txn, &zero, result);
    }

    return (uint8_t)(success ^ 1U);
}

static uint8_t dr_compare_less_than(
    const struct dr_word *left,
    const struct dr_word *right,
    size_t width,
    enum dr_word_signedness signedness,
    struct drtz_txn *txn,
    struct drtz_node *result
)
{
    uint8_t less_than = 0U;
    uint8_t decided = 0U;
    uint8_t success;

    /*
     * Initialize node 0 and 1 for result
     */
    struct drtz_node zero;
    struct drtz_node one;

    drtz_node_init_zero(&zero);
    drtz_node_init_one(&one);

    if (signedness == DR_WORD_UNSIGNED) {
        for (size_t i = width; i-- > 0U;) {
            if (decided == 0U && left->bits[i].rail0 != right->bits[i].rail0) {
                less_than = (uint8_t)(right->bits[i].rail0 > left->bits[i].rail0);
                decided = 1U;
            }
        }
    } else {
        for (size_t i = width; i-- > 0U;) {
            if (decided == 0U && left->bits[i].rail0 != right->bits[i].rail0) {
                if (i == width - 1U) {
                    less_than = (uint8_t)(left->bits[i].rail0 > right->bits[i].rail0);
                } else {
                    less_than = (uint8_t)(right->bits[i].rail0 > left->bits[i].rail0);
                }

                decided = 1U;
            }
        }
    }

    if (less_than) {
        success = drtz_cp_node_txn(txn, &one, result);
    } else {
        success = drtz_cp_node_txn(txn, &zero, result);
    }

    return (uint8_t)(success ^ 1U);
}

static uint8_t dr_compare_greater_than(
    const struct dr_word *left,
    const struct dr_word *right,
    size_t width,
    enum dr_word_signedness signedness,
    struct drtz_txn *txn,
    struct drtz_node *result
)
{
    uint8_t greater_than = 0U;
    uint8_t decided = 0U;
    uint8_t success;

    /*
     * Initialize node 0 and 1 for result
     */
    struct drtz_node zero;
    struct drtz_node one;

    drtz_node_init_zero(&zero);
    drtz_node_init_one(&one);

    if (signedness == DR_WORD_UNSIGNED) {
        for (size_t i = width; i-- > 0U;) {
            if (decided == 0U && left->bits[i].rail0 != right->bits[i].rail0) {
                greater_than = (uint8_t)(right->bits[i].rail0 < left->bits[i].rail0);
                decided = 1U;
            }
        }
    } else {
        for (size_t i = width; i-- > 0U;) {
            if (decided == 0U && left->bits[i].rail0 != right->bits[i].rail0) {
                if (i == width - 1U) {
                    greater_than = (uint8_t)(left->bits[i].rail0 < right->bits[i].rail0);
                } else {
                    greater_than = (uint8_t)(right->bits[i].rail0 < left->bits[i].rail0);
                }

                decided = 1U;
            }
        }
    }

    if (greater_than) {
        success = drtz_cp_node_txn(txn, &one, result);
    } else {
        success = drtz_cp_node_txn(txn, &zero, result);
    }

    return (uint8_t)(success ^ 1U);
}

/*
 * Invert a successfully committed comparison result.
 */
static uint8_t dr_compare_invert_result(
    struct drtz_txn *txn,
    struct drtz_node *result
)
{
    uint8_t error = 0U;
    uint8_t success;
    struct drtz_node inverted = {0};
    drtz_node_init_zero(&inverted);

    success = drtz_dnot_txn(txn, result, &inverted);
    error |= (uint8_t)(success ^ 1U);

    success = drtz_cp_node_txn(txn, &inverted, result);
    error |= (uint8_t)(success ^ 1U);

    return error;
}

uint8_t dr_compare(
    const struct dr_word *a,
    const struct dr_word *b,
    struct drtz_node *result,
    enum dr_compare_operation operation
)
{
    /* Validate public arguments before using their metadata. */
    if (dr_compare_args_valid(a, b, result, operation) != 1U) {
        return 0U;
    }

    /* Initialize left right as a and b*/
    const struct dr_word *left = a;
    const struct dr_word *right = b;

    /* Find max width */
    size_t width = (a->width >= b->width) ? a->width : b->width;

    /* Initialize the new word. */
    struct dr_word new_word = {0};
    struct drtz_node new_word_bits[width];

    if (dr_compare_normalize(
            a,
            b,
            &left,
            &right,
            &new_word,
            new_word_bits,
            &width
        ) != 1U) {
        return 0U;
    }

    /* Initialize the sticky error flag */
    uint8_t error = 0U;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /* All Comparisons */
    if (operation == DR_COMPARE_EQ) {
        error |= dr_compare_equal(left, right, width, &txn, result);
    } else if (operation == DR_COMPARE_LT) {
        error |= dr_compare_less_than(left, right, width, a->signedness, &txn, result);
    } else if (operation == DR_COMPARE_GT) {
        error |= dr_compare_greater_than(left, right, width, a->signedness, &txn, result);
    } else if (operation == DR_COMPARE_NOT_EQ) {
        error |= dr_compare_equal(left, right, width, &txn, result);
        error |= dr_compare_invert_result(&txn, result);
    } else if (operation == DR_COMPARE_LT_EQ) {
        error |= dr_compare_greater_than(left, right, width, a->signedness, &txn, result);
        error |= dr_compare_invert_result(&txn, result);
    } else if (operation == DR_COMPARE_GT_EQ) {
        error |= dr_compare_less_than( left, right, width, a->signedness, &txn, result);
        error |= dr_compare_invert_result(&txn, result);
    }

    return (uint8_t)(error == 0U);
}
