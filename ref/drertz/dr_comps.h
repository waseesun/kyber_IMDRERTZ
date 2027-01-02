#ifndef DR_COMPS_H
#define DR_COMPS_H

#include <stdint.h>
#include "word.h"
#include "drtz_node.h"

/*
 * Comparison operation.
 */
enum dr_compare_operation {
    DR_COMPARE_EQ = 0U,
    DR_COMPARE_GT,
    DR_COMPARE_LT,
    DR_COMPARE_NOT_EQ,
    DR_COMPARE_GT_EQ,
    DR_COMPARE_LT_EQ
};

uint8_t dr_compare(
    const struct dr_word *a,
    const struct dr_word *b,
    struct drtz_node *result,
    enum dr_compare_operation operation
);

#endif
