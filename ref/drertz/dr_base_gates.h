#ifndef DR_BASE_GATES_H
#define DR_BASE_GATES_H

#include "drtz_node.h"

uint8_t dr_not_gate(
    const struct drtz_node *a,
    struct drtz_node *y
);

uint8_t dr_and_gate(
    const struct drtz_node *a,
    const struct drtz_node *b,
    struct drtz_node *y
);

uint8_t dr_or_gate(
    const struct drtz_node *a,
    const struct drtz_node *b,
    struct drtz_node *y
);

#endif