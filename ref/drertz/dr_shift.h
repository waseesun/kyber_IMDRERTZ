#ifndef DR_SHIFT_H
#define DR_SHIFT_H

#include <stddef.h>
#include <stdint.h>
#include "word.h"

/*
 * Logical left shift.
 */
uint8_t dr_left_shift(
    size_t shift_amount,
    struct dr_word *src,
    struct dr_word *result,
    enum dr_word_signedness signedness
);

/*
 * Logical or arithmetic right shift.
 *
 * DR_WORD_UNSIGNED: logical right shift.
 * DR_WORD_SIGNED:   arithmetic right shift.
 */
uint8_t dr_right_shift(
    size_t shift_amount,
    struct dr_word *src,
    struct dr_word *result,
    enum dr_word_signedness signedness
);

#endif