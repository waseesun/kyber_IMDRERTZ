
#ifndef WORD_H
#define WORD_H

#include <stddef.h>
#include <stdint.h>
#include "drtz_node.h"

#define DR_WORD_MAX_WIDTH 32U

/*
 * Sign of a multi-bit encoded word..
 */
enum dr_word_signedness {
    DR_WORD_UNSIGNED = 0,
    DR_WORD_SIGNED = 1
};

/*
 * Declared mathematical range of a word.
 */
struct dr_word_range {
    int64_t min;
    int64_t max;
};

/*
 * Scalar word representation.
 *
 * Each element of bits[] represents one logical bit encoded as
 * a dual-rail drtz_node.
 *
 * Bit ordering:
 *     bits[0]         = least significant bit
 *     bits[width - 1] = most significant bit
 */
struct dr_word {
    struct drtz_node *bits;
    size_t width;
    enum dr_word_signedness signedness;
    struct dr_word_range range;
};

uint8_t dr_word_init(
    struct dr_word *word,
    struct drtz_node *storage,
    size_t width,
    enum dr_word_signedness signedness,
    int64_t range_min,
    int64_t range_max
);
uint8_t dr_word_bin_represent(
    struct dr_word *word,
    struct drtz_node *storage,
    size_t decimal_number
);
uint8_t dr_word_is_valid(const struct dr_word *word);
uint8_t dr_adder_arguments_valid(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *sum,
    struct drtz_node *carry_in,
    struct drtz_node *carry_out
); 

#endif
