#ifndef DR_ADV_GATES_H
#define DR_ADV_GATES_H

#include <stdint.h>
#include "drtz_node.h"

/*
 * DXOR transaction:
 *
 *   N_A = DNOT(A)
 *   N_B = DNOT(B)
 *   T   = DAND(A, N_B)
 *   U   = DAND(N_A, B)
 *   Y   = DOR(T, U)
 *
 * Result:
 *   Y = A XOR B
 *
 * Internal nodes:
 *   n_a, n_b, t, u
 */
struct dr_dxor {
    struct drtz_node *source_a;
    struct drtz_node *source_b;
    struct drtz_node *dest_y;
    struct drtz_node n_a;
    struct drtz_node n_b;
    struct drtz_node t;
    struct drtz_node u;
};


/*
 * DMUX transaction:
 *
 *   N_S = DNOT(S)
 *   T   = DAND(S, A)
 *   U   = DAND(N_S, B)
 *   Y   = DOR(T, U)
 *
 * Result:
 *   Y = S ? A : B
 *
 * Internal nodes:
 *   n_s, t, u
 */
struct dr_dmux {
    struct drtz_node *source_s;
    struct drtz_node *source_a;
    struct drtz_node *source_b;
    struct drtz_node *dest_y;
    struct drtz_node n_s;
    struct drtz_node t;
    struct drtz_node u;
};

uint8_t drtz_xor_txn(
    struct dr_dxor *dxor,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *dest_y
);

uint8_t drtz_mux_txn(
    struct dr_dmux *dmux,
    struct drtz_node *source_s,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *dest_y
);

#endif
