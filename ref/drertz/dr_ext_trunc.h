#ifndef DR_EXT_TRUNC_H
#define DR_EXT_TRUNC_H

#include "word.h"
#include <stdint.h>

/* Extend an unsigned word with encoded zeros. */
uint8_t dr_zero_extend(
    const struct dr_word *src,
    struct dr_word *dst
);

/* Extend a signed word by replicating its sign bit. */
uint8_t dr_sign_extend(
    const struct dr_word *src,
    struct dr_word *dst
);

/* Explicitly truncate a word to a narrower width. */
uint8_t dr_truncate(
    const struct dr_word *src,
    struct dr_word *dst
);

#endif