/*
 * Dual Rail One Bit Half Adder
 */
#include <stddef.h>
#include "drtz_txn.h"
#include "dr_adv_gates.h"
#include "dr_hadder.h"

/*
 * Execute one complete dual-rail RTZ one-bit half-adder transaction.
 *
 * Inputs:
 *   d1b_hadder - caller-owned half-adder transaction structure
 *   source_a   - first operand
 *   source_b   - second operand
 *
 * Outputs:
 *   dest_s     - sum
 *   dest_k     - carry-out
 *
 * Returns:
 *   1U: Complete half-adder transaction succeeded.
 *   0U: Transaction failed.
 */
uint8_t dr_1b_hadder_txn(
    struct dr_1b_hadder *d1b_hadder,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *dest_s,
    struct drtz_node *dest_k
)
{
    /* Validate mandatory pointers. */
    if (d1b_hadder == NULL ||
        source_a == NULL ||
        source_b == NULL ||
        dest_s == NULL ||
        dest_k == NULL ||
        dest_s == source_a ||
        dest_s == source_b ||
        dest_k == source_a ||
        dest_k == source_b ||
        dest_s == dest_k) {
        return 0U;
    }

    /* Initialize the sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize half-adder transaction metadata. */
    d1b_hadder->source_a = source_a;
    d1b_hadder->source_b = source_b;
    d1b_hadder->dest_s = dest_s;
    d1b_hadder->dest_k = dest_k;

    /* Initialize the reusable xor transaction. */
    struct dr_dxor dxor = {0};

    /* Initialize the reusable and/or transaction. */
    struct drtz_txn txn = {0};

    /* Calculate S = A XOR B */
    success = drtz_xor_txn(
        &dxor,
        d1b_hadder->source_a,
        d1b_hadder->source_b,
        d1b_hadder->dest_s
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate K = A AND B */
    success = drtz_dand_dor_txn(
        &txn,
        d1b_hadder->source_a,
        d1b_hadder->source_b,
        d1b_hadder->dest_k,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}