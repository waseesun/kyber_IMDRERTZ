/*
* Dual Rail One Bit Full Adder
*/
#include <stddef.h>
#include "drtz_txn.h"
#include "dr_adv_gates.h"
#include "dr_fadder.h"

/*
 * Execute one complete dual-rail RTZ one-bit full-adder transaction.
 *
 * Inputs:
 *   dr_1b_fadder - caller-owned DMUX transaction structure
 *   source_a     - first operand
 *   source_b     - second operand
 *   source_c     - carry-in
 *
 * Outputs:
 *   dest_s   - sum
 *   dest_k   - carry-out
 *
 * Returns:
 *   1U: Complete full-adder transaction succeeded.
 *   0U: Transaction failed.
 */
uint8_t dr_1b_fadder_txn(
    struct dr_1b_fadder *d1b_fadder,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *source_c,
    struct drtz_node *dest_s,
    struct drtz_node *dest_k
)
{
    /* Validate mandatory pointers. */
    if (d1b_fadder == NULL ||
        source_a == NULL ||
        source_b == NULL ||
        source_c == NULL ||
        dest_s == NULL ||
        dest_k == NULL ||
        dest_s == source_a ||
        dest_s == source_b ||
        dest_s == source_c ||
        dest_k == source_a ||
        dest_k == source_b ||
        dest_k == source_c ||
        dest_s == dest_k) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize full-adder transaction metadata. */
    d1b_fadder->source_a = source_a;
    d1b_fadder->source_b = source_b;
    d1b_fadder->source_c = source_c;
    d1b_fadder->dest_s = dest_s;
    d1b_fadder->dest_k = dest_k;

    /* Initialize internal intermediate nodes. */
    drtz_node_init_zero(&d1b_fadder->p);
    drtz_node_init_zero(&d1b_fadder->g);
    drtz_node_init_zero(&d1b_fadder->h);

    /* Initialize the reusable xor transaction. */
    struct dr_dxor dxor = {0};

    /* Initialize the reusable and/or transaction. */
    struct drtz_txn txn = {0};

    /* Calculate P = A XOR B */
    success = drtz_xor_txn(
        &dxor,
        d1b_fadder->source_a,
        d1b_fadder->source_b,
        &d1b_fadder->p
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate G = A AND B */
    success = drtz_dand_dor_txn(
        &txn,
        d1b_fadder->source_a,
        d1b_fadder->source_b,
        &d1b_fadder->g,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate H = P AND C */
    success = drtz_dand_dor_txn(
        &txn,
        &d1b_fadder->p,
        d1b_fadder->source_c,
        &d1b_fadder->h,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate S = P XOR C */
    success = drtz_xor_txn(
        &dxor,
        &d1b_fadder->p,
        d1b_fadder->source_c,
        d1b_fadder->dest_s
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate K = G OR H */
    success = drtz_dand_dor_txn(
        &txn,
        &d1b_fadder->g,
        &d1b_fadder->h,
        d1b_fadder->dest_k,
        DRTZ_GATE_OR
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}
