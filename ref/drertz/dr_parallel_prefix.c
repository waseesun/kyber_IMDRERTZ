/*
* Dual Rail One Word Parallel Prefix Adder (Kogge-Stone)
*/
#include <stdint.h>
#include "drtz_txn.h"
#include "dr_adv_gates.h"
#include "dr_parallel_prefix.h"

/*
 * Initial prefix generation:
 *
 * P_out = A_i XOR B_i
 * G_out = A_i AND B_i
 */
static uint8_t dr_prefix_init_pg(
    struct drtz_node *a_i,
    struct drtz_node *b_i,
    struct drtz_node *p_out,
    struct drtz_node *g_out
)
{
    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable xor transaction. */
    struct dr_dxor dxor = {0};

    /* Initialize the reusable and/or transaction. */
    struct drtz_txn txn = {0};

    /* P_out = A_I XOR B_I */
    success = drtz_xor_txn(
        &dxor,
        a_i,
        b_i,
        p_out
    );
    error |= (uint8_t)(success ^ 1U);

    /* G_out = A_I AND B_I */
    success = drtz_dand_dor_txn(
        &txn,
        a_i,
        b_i,
        g_out,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}

/*
 * Combine two prefix groups:
 *
 *   P_out = P_high AND P_low
 *   G_out = G_high OR (P_high AND G_low)
 *
 * All nodes are dual-rail RTZ nodes.
 *
 * Returns:
 *   1U: Both P and G calculations succeeded.
 *   0U: Invalid arguments or transaction failure.
 */
static uint8_t dr_prefix_combine_pg(
    struct drtz_node *p_high,
    struct drtz_node *g_high,
    struct drtz_node *p_low,
    struct drtz_node *g_low,
    struct drtz_node *p_out,
    struct drtz_node *g_out
)
{
    /* Initialize sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable and/or transaction. */
    struct drtz_txn txn = {0};

    /* Temporary temp node for G_out. */
    struct drtz_node temp;

    /* Initialize temporary destinations to valid state. */
    drtz_node_init_zero(&temp);

    /* P_out = P_high AND P_low */
    success = drtz_dand_dor_txn(
        &txn,
        p_high,
        p_low,
        p_out,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* temp = P_high AND G_low */
    success = drtz_dand_dor_txn(
        &txn,
        p_high,
        g_low,
        &temp,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* G_out = G_high OR temp */
    success = drtz_dand_dor_txn(
        &txn,
        g_high,
        &temp,
        g_out,
        DRTZ_GATE_OR
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}

/*
 * Compute the carry from a completed prefix group.
 *
 * carry_out = G_prefix OR (P_prefix AND carry_in)
 *
 * Returns:
 *   1U: Carry computation succeeded.
 *   0U: One or more transactions failed.
 */
static uint8_t dr_prefix_compute_carry(
    struct drtz_node *p_prefix,
    struct drtz_node *g_prefix,
    struct drtz_node *carry_in,
    struct drtz_node *carry_out
)
{
    /* Initialize sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable and/or transaction. */
    struct drtz_txn txn = {0};

    /* Temporary temp node for G_out. */
    struct drtz_node temp;

    /* Initialize temporary destinations to valid state. */
    drtz_node_init_zero(&temp);

    /* temp = P_prefix AND carry_in */
    success = drtz_dand_dor_txn(
        &txn,
        p_prefix,
        carry_in,
        &temp,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* carry_out = G_prefix OR temp */
    success = drtz_dand_dor_txn(
        &txn,
        g_prefix,
        &temp,
        carry_out,
        DRTZ_GATE_OR
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}

/*
 * Kogge-Stone parallel-prefix adder.
 *
 * Computes:
 *   sum       = a + b + carry_in
 *   carry_out = final carry
 *
 * Uses reusable prefix scratch storage internally.
 *
 * Returns:
 *   1 on success
 *   0 on failure
 */
uint8_t dr_parallel_prefix(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *sum,
    struct drtz_node *carry_in,
    struct drtz_node *carry_out
)
{
    /* Validate mandatory pointers. */
    if (dr_adder_arguments_valid(
            a, b, sum, carry_in, carry_out) != 1U) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /* Initialize the reusable xor transaction. */
    struct dr_dxor dxor = {0};

    /* Initial propagate and generate storage. */
    struct drtz_node p[sum->width];
    struct drtz_node g[sum->width];

    /* Initialize P/G destinations to Valid state. */
    for (size_t i = 0U; i < a->width; i++) {
        drtz_node_init_zero(&p[i]);
        drtz_node_init_zero(&g[i]);
    }

    /* Generate initial propagate and generate values. */
    for (size_t i = 0U; i < a->width; i++) {
        success = dr_prefix_init_pg(
            &a->bits[i],
            &b->bits[i],
            &p[i],
            &g[i]
        );

        error |= (uint8_t)(success ^ 1U);
    }

    /* Temporary P/G output nodes for prefix combination. */
    struct drtz_node p_o_temp;
    struct drtz_node g_o_temp;

    /* Initialize temporary destinations to valid state. */
    drtz_node_init_zero(&p_o_temp);
    drtz_node_init_zero(&g_o_temp);

    /* Kogge-Stone prefix stages. */
    for (size_t distance = 1U; distance < sum->width; distance <<= 1U) {
        /* Process all positions that have a lower group. */
        for (size_t i = sum->width; i-- > distance;) {
            success = dr_prefix_combine_pg(
                &p[i],
                &g[i],
                &p[i - distance],
                &g[i - distance],
                &p_o_temp,
                &g_o_temp
            );
            error |= (uint8_t)(success ^ 1U);

            success = drtz_cp_node_txn(&txn, &p_o_temp, &p[i]);
            error |= (uint8_t)(success ^ 1U);

            success = drtz_cp_node_txn(&txn, &g_o_temp, &g[i]);
            error |= (uint8_t)(success ^ 1U);
        }
    }

    /*
    * Generate the final sum and carry-out.
    *
    * S_i = (A_i XOR B_i) XOR C_i
    *
    * C_0 = carry_in
    *
    * C_i = G_(i-1:0) OR (P_(i-1:0) AND carry_in)
    *
    * The final carry is:
    *
    * C_n = G_(n-1:0) OR (P_(n-1:0) AND carry_in)
    */
    struct drtz_node carry_i;
    drtz_node_init_zero(&carry_i);

    /* Temporary temp node for temp sum */
    struct drtz_node temp_sum;
    drtz_node_init_zero(&temp_sum);

    /* Generate every sum bit. */
    for (size_t i = 0U; i < sum->width; i++) {
        /*
        * Bit zero uses the external carry-in.
        * Other bits calculate their carry from the
        * completed prefix group immediately below them.
        */
        if (i == 0U) {
            success = drtz_xor_txn(
                &dxor,
                &a->bits[i],
                &b->bits[i],
                &temp_sum
            );
            error |= (uint8_t)(success ^ 1U);

            success = drtz_xor_txn(
                &dxor,
                &temp_sum,
                carry_in,
                &sum->bits[i]
            );
            error |= (uint8_t)(success ^ 1U);
        } else {
            success = dr_prefix_compute_carry(
                &p[i - 1U],
                &g[i - 1U],
                carry_in,
                &carry_i
            );
            error |= (uint8_t)(success ^ 1U);

            success = drtz_xor_txn(
                &dxor,
                &a->bits[i],
                &b->bits[i],
                &temp_sum
            );
            error |= (uint8_t)(success ^ 1U);

            /* Then calculate (A_i XOR B_i) XOR C_i. */
            success = drtz_xor_txn(
                &dxor,
                &temp_sum,
                &carry_i,
                &sum->bits[i]
            );
            error |= (uint8_t)(success ^ 1U);
        }
    }

    /* Calculate the final carry-out. */
    success = dr_prefix_compute_carry(
        &p[sum->width - 1U],
        &g[sum->width - 1U],
        carry_in,
        carry_out
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}
