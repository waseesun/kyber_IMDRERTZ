/*
 * Word Validation for Multiple bit Ops
 */
#include <stdint.h>
#include "drtz_txn.h"
#include "word.h"

/* Find out whether the word is valid */
uint8_t dr_word_is_valid(const struct dr_word *word)
{
    uint64_t width_limit;
    int64_t signed_min;
    int64_t signed_max;

    if (word == NULL) {
        return 0U;
    }

    if (word->bits == NULL) {
        return 0U;
    }

    /*
     * The supported word width is explicitly limited to
     * 1 through DR_WORD_MAX_WIDTH bits.
     */
    if ((word->width == 0U) ||
        (word->width > DR_WORD_MAX_WIDTH)) {
        return 0U;
    }

    if ((word->signedness != DR_WORD_UNSIGNED) &&
        (word->signedness != DR_WORD_SIGNED)) {
        return 0U;
    }

    if (word->range.min > word->range.max) {
        return 0U;
    }

    /*
     * Validate that the declared range fits the logical
     * representation selected by width and signedness.
     */
    if (word->signedness == DR_WORD_UNSIGNED) {
        width_limit = (UINT64_C(1) << word->width) - UINT64_C(1);

        if (word->range.min < 0) {
            return 0U;
        }

        if ((uint64_t)word->range.max > width_limit) {
            return 0U;
        }
    } else {
        signed_min = -(INT64_C(1) << (word->width - 1U));
        signed_max = (INT64_C(1) << (word->width - 1U)) - INT64_C(1);

        if (word->range.min < signed_min) {
            return 0U;
        }

        if (word->range.max > signed_max) {
            return 0U;
        }
    }

    return 1U;
}

/* Initialize a word */
uint8_t dr_word_init(
    struct dr_word *word,
    struct drtz_node *storage,
    size_t width,
    enum dr_word_signedness signedness,
    int64_t range_min,
    int64_t range_max
)
{
    if (word == NULL || storage == NULL) {
        return 0U;
    }

    word->bits = storage;
    word->width = width;
    word->signedness = signedness;
    word->range.min = range_min;
    word->range.max = range_max;

    if (dr_word_is_valid(word) != 1U) {
        return 0U;
    }

    /* Initialize every node to valid node */
    for (size_t i = 0U; i < width; i++) {
        drtz_node_init_zero(&storage[i]);
    }

    return 1U;
}

/* Transfer a decimal to a binary dr_word */
uint8_t dr_word_bin_represent(
    struct dr_word *word,
    struct drtz_node *storage,
    size_t decimal_number
)
{
    /* Validate transaction and mandatory node pointers. */
    if (dr_word_is_valid(word) != 1U) {
        return 0U;
    }

    if (storage == NULL || storage != word->bits) {
        return 0U;
    }

    /* Validate that the decimal value fits the declared range. */
    if ((uint64_t)decimal_number > (uint64_t)INT64_MAX) {
        return 0U;
    }

    if ((int64_t)decimal_number < word->range.min ||
        (int64_t)decimal_number > word->range.max) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /*
     * Initialize nodes 0 and 1
     */
    struct drtz_node zero;
    struct drtz_node one;

    drtz_node_init_zero(&zero);
    drtz_node_init_one(&one);

    /* Represent the decimal number using LSB-first storage. */
    for (size_t i = 0U; i < word->width; i++) {
        uint8_t bit = (uint8_t)((decimal_number >> i) & 1U);

        if (bit == 0U) {
            success = drtz_cp_node_txn(
                &txn,
                &zero,
                &storage[i]
            );
        } else {
            success = drtz_cp_node_txn(
                &txn,
                &one,
                &storage[i]
            );
        }

        error |= (uint8_t)(success ^ 1U);
    }

    return (uint8_t)(error == 0U);
}

/*
 * Validate public arguments and word metadata.
 */
uint8_t dr_adder_arguments_valid(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *sum,
    struct drtz_node *carry_in,
    struct drtz_node *carry_out
) 
{
    if (a == NULL || b == NULL ||
        carry_in == NULL || sum == NULL ||
        carry_out == NULL) {
        return 0U;
    }

    if (dr_word_is_valid(a) != 1U ||
        dr_word_is_valid(b) != 1U ||
        dr_word_is_valid(sum) != 1U) {
        return 0U;
    }

    if (a->width != b->width ||
        a->width != sum->width) {
        return 0U;
    }

    if (a->signedness != b->signedness ||
        a->signedness != sum->signedness) {
        return 0U;
    }

    if (carry_in == carry_out) {
        return 0U;
    }

    return 1U;
}
