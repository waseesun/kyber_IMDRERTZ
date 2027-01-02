#ifndef DR_RIPPLE_H
#define DR_RIPPLE_H

#include "word.h"
#include "drtz_node.h"

uint8_t dr_ripple(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *sum,
    struct drtz_node *carry_in,
    struct drtz_node *carry_out
);

#endif