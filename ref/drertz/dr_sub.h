#ifndef DR_SUB_H
#define DR_SUB_H

#include <stdint.h>
#include "word.h"
#include "drtz_node.h"

enum dr_sub_algorithm {
    DR_SUB_RIPPLE = 0,
    DR_SUB_PARALLEL_PREFIX = 1
};

uint8_t dr_sub(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *diff,
    struct drtz_node *carry_out,
    struct drtz_node *borrow_out,
    struct drtz_node *overflow_out,
    enum dr_sub_algorithm algorithm
);

#endif
