/*
* Dual Rail XOR and MUX Gates using Base Gate Transaction of Nodes 
*/
#include <stddef.h>
#include "drtz_txn.h"
#include "dr_adv_gates.h"

/*
 * Execute one complete dual-rail RTZ XOR transaction.
 *
 * Inputs:
 *   dxor     - caller-owned DXOR transaction structure
 *   source_a - first externally supplied source
 *   source_b - second externally supplied source
 *   dest_y   - externally supplied destination
 *
 * Returns:
 *   1U: Complete DXOR transaction succeeded.
 *   0U: Transaction failed.
 */
uint8_t drtz_xor_txn(
    struct dr_dxor *dxor,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *dest_y
)
{
    /* Validate mandatory pointers. */
    if (dxor == NULL ||
        source_a == NULL ||
        source_b == NULL ||
        dest_y == NULL ||
        dest_y == source_a ||
        dest_y == source_b) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize DXOR transaction metadata. */
    dxor->source_a = source_a;
    dxor->source_b = source_b;
    dxor->dest_y = dest_y;

    /* Initialize internal intermediate nodes. */
    drtz_node_init_zero(&dxor->n_a);
    drtz_node_init_zero(&dxor->n_b);
    drtz_node_init_zero(&dxor->t);
    drtz_node_init_zero(&dxor->u);

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /* Calculate Not A */
    success = drtz_dnot_txn(&txn, dxor->source_a, &dxor->n_a);
    error |= (uint8_t)(success ^ 1U);

    /* Calculate NOT B. */
    success = drtz_dnot_txn(&txn, dxor->source_b, &dxor->n_b);
    error |= (uint8_t)(success ^ 1U);

    /* Calculate T = A AND NOT B. */
    success = drtz_dand_dor_txn(
        &txn,
        dxor->source_a,
        &dxor->n_b,
        &dxor->t,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate U = NOT A AND B. */
    success = drtz_dand_dor_txn(
        &txn,
        &dxor->n_a,
        dxor->source_b,
        &dxor->u,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate Y = T OR U. */
    success = drtz_dand_dor_txn(
        &txn,
        &dxor->t,
        &dxor->u,
        dxor->dest_y,
        DRTZ_GATE_OR
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}

/*
 * Execute one complete dual-rail RTZ MUX transaction.
 *
 * Inputs:
 *   dmux     - caller-owned DMUX transaction structure
 *   source_s - externally supplied selector
 *   source_a - data input selected when S = 1
 *   source_b - data input selected when S = 0
 *   dest_y   - externally supplied destination
 *
 * Returns:
 *   1U: Complete DMUX transaction succeeded.
 *   0U: Transaction failed.
 */
uint8_t drtz_mux_txn(
    struct dr_dmux *dmux,
    struct drtz_node *source_s,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *dest_y
)
{
    /* Validate transaction and mandatory node pointers. */
    if (dmux == NULL ||
        source_s == NULL ||
        source_a == NULL ||
        source_b == NULL ||
        dest_y == NULL ||
        dest_y == source_s ||
        dest_y == source_a ||
        dest_y == source_b) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize DMUX transaction metadata. */
    dmux->source_s = source_s;
    dmux->source_a = source_a;
    dmux->source_b = source_b;
    dmux->dest_y = dest_y;

    /* Initialize internal intermediate nodes. */
    drtz_node_init_zero(&dmux->n_s);
    drtz_node_init_zero(&dmux->t);
    drtz_node_init_zero(&dmux->u);

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /* Calculate NOT S. */
    success = drtz_dnot_txn(&txn, dmux->source_s, &dmux->n_s);
    error |= (uint8_t)(success ^ 1U);

    /* Calculate T = S AND A. */
    success = drtz_dand_dor_txn(
        &txn,
        dmux->source_s,
        dmux->source_a,
        &dmux->t,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate U = NOT S AND B. */
    success = drtz_dand_dor_txn(
        &txn,
        &dmux->n_s,
        dmux->source_b,
        &dmux->u,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    /* Calculate Y = T OR U. */
    success = drtz_dand_dor_txn(
        &txn,
        &dmux->t,
        &dmux->u,
        dmux->dest_y,
        DRTZ_GATE_OR
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}
