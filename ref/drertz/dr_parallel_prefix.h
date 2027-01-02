#ifndef DR_PARALLEL_PREFIX_H
#define DR_PARALLEL_PREFIX_H

#include <stdint.h>
#include "word.h"
#include "drtz_node.h"

uint8_t dr_parallel_prefix(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *sum,
    struct drtz_node *carry_in,
    struct drtz_node *carry_out
);

#endif
