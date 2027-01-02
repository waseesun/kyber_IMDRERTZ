#ifndef DR_HADDER_H
#define DR_HADDER_H

#include <stdint.h>
#include "drtz_node.h"

/*
 * One-bit half-adder transaction.
 *
 * Inputs:
 *   source_a : Operand A
 *   source_b : Operand B
 *
 * Outputs:
 *   dest_s   : Sum
 *   dest_k   : Carry-out
 *
 * The external input and output nodes are supplied by the
 * calling parent transaction.
 */
struct dr_1b_hadder {
    struct drtz_node *source_a;
    struct drtz_node *source_b;
    struct drtz_node *dest_s;
    struct drtz_node *dest_k;
};

uint8_t dr_1b_hadder_txn(
    struct dr_1b_hadder *d1b_hadder,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *dest_s,
    struct drtz_node *dest_k
);

#endif