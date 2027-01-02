#ifndef DR_FADDER_H
#define DR_FADDER_H

#include <stdint.h>
#include "drtz_node.h"

/*
 * One-bit full-adder transaction.
 *
 * Inputs:
 *   source_a : Operand A
 *   source_b : Operand B
 *   source_c : Carry-in
 *
 * Outputs:
 *   dest_s   : Sum
 *   dest_k   : Carry-out
 *
 * Internal intermediate nodes:
 *   p = A XOR B
 *   g = A AND B
 *   h = P AND C
 *
 * Final equations:
 *   S = P XOR C
 *   K = G OR H
 *
 * The external input and output nodes are supplied by the
 * calling parent transaction.
 *
 * The intermediate nodes are owned by this transaction.
 */
struct dr_1b_fadder {
    struct drtz_node *source_a;
    struct drtz_node *source_b;
    struct drtz_node *source_c;
    struct drtz_node *dest_s;
    struct drtz_node *dest_k;
    struct drtz_node p;
    struct drtz_node g;
    struct drtz_node h;
};

uint8_t dr_1b_fadder_txn(
    struct dr_1b_fadder *d1b_fadder,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *source_c,
    struct drtz_node *dest_s,
    struct drtz_node *dest_k
);

#endif
