/*
* Dual Rail Base Gate Transaction of Nodes using RTZ
*/
#include <stddef.h>
#include "swb.h"
#include "dr_base_gates.h"
#include "drtz_txn.h"

/*
 * Select a destination node branchlessly.
 *
 * condition = 1: select when_true
 * condition = 0: select when_false
 */
static struct drtz_node *dr_ct_select_node(
    struct drtz_node *when_true,
    struct drtz_node *when_false,
    uint8_t condition
)
{
    uintptr_t mask = (uintptr_t)0 - (uintptr_t)(condition & 1U);

    return (struct drtz_node *)(
        ((uintptr_t)when_true & mask) |
        ((uintptr_t)when_false & ~mask)
    );
}

/*
 * Execute one dual-rail RTZ node-copy transaction.
 *
 * Responsibilities:
 *   - Validate transaction arguments and the source node.
 *   - Initialize and verify the independent Safe Work Bank.
 *   - Precharge the actual destination.
 *   - Select the actual or fallback execution path.
 *   - Begin destination evaluation.
 *   - Copy the selected source's dual-rail encoding.
 *   - Validate and commit the selected destination.
 *   - Preserve all failures in the transaction's local error status.
 *
 * The source remains unchanged.
 * A successful fallback does not make the actual transaction successful.
 *
 * Returns:
 *   1U: Actual node-copy transaction completed successfully.
 *   0U: Transaction or fallback execution failed.
 */
uint8_t drtz_cp_node_txn(
    struct drtz_txn *txn,
    struct drtz_node *source,
    struct drtz_node *destination
)
{
    /* Validate mandatory pointers. */
    if (txn == NULL || 
        source == NULL ||
        destination == NULL ||
        destination == source) {
        return 0U;
    }

    /* Initialize the internal Safe Work Bank. */
    struct drtz_swb swb;
    uint8_t swb_init_ok = drtz_swb_init(&swb);

    if (swb_init_ok != 1U) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize transaction metadata. */
    txn->source_a = source;
    txn->source_b = NULL;
    txn->destination = destination;

    /*
     * Input validation.
     */
    success = drtz_node_is_valid(txn->source_a);
    error |= (uint8_t)(success ^ 1U);

    /*
     * Precharge the destination node before gadget evaluation.
     */
    success = drtz_node_precharge(txn->destination);
    error |= (uint8_t)(success ^ 1U);

    /*
     * Select destination and operand using the same decision.
     */
    uint8_t use_swb = (uint8_t)(error != 0U);

    struct drtz_node *chosen_source = dr_ct_select_node(
        &swb.safe_source_a,
        txn->source_a,
        use_swb
    );

    struct drtz_node *selected_destination = dr_ct_select_node(
        &swb.safe_destination,
        txn->destination,
        use_swb
    );

    /*
     * Begin destination evaluation after successful precharge.
     */
    uint8_t execution_error = 0U;
    success = drtz_node_begin_evaluation(selected_destination);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Put source node valuess in destination node
     */
    selected_destination->rail0 = chosen_source->rail0;
    selected_destination->rail1 = chosen_source->rail1;

    /*
     * Validate the evaluated destination without committing it.
     */
    success = drtz_node_validate_evaluated(selected_destination);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Authorize commit only when:
     * 1. The destination passed validation.
     * 2. No earlier execution-stage error occurred.
     */
    uint8_t commit_authorization = (uint8_t)(execution_error == 0U);

    /*
     * Commit the destination after successful evaluated-node validation.
     */
    success = drtz_node_commit(selected_destination, commit_authorization);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Propagate execution errors to the transaction.
     */
    error |= execution_error;

    return (uint8_t)(error == 0U);
}


/*
 * Execute one dual-rail RTZ NOT transaction.
 *
 * Responsibilities:
 *   - Validate transaction arguments and source node.
 *   - Initialize and verify the independent Safe Work Bank.
 *   - Precharge the actual destination.
 *   - Select the actual or fallback execution path.
 *   - Evaluate the NOT gate.
 *   - Validate and commit the selected destination.
 *   - Preserve all failures in the sticky transaction error.
 *
 * Returns:
 *   1U: Actual transaction completed successfully.
 *   0U: Transaction or fallback execution failed.
 */
uint8_t drtz_dnot_txn(
    struct drtz_txn *txn,
    struct drtz_node *source,
    struct drtz_node *destination
)
{
    /* Validate mandatory pointers. */
    if (txn == NULL || 
        source == NULL ||
        destination == NULL ||
        destination == source) {
        return 0U;
    }

    /* Initialize the internal Safe Work Bank. */
    struct drtz_swb swb;
    uint8_t swb_init_ok = drtz_swb_init(&swb);

    if (swb_init_ok != 1U) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize transaction metadata. */
    txn->source_a = source;
    txn->source_b = NULL;
    txn->destination = destination;

    /*
     * Input validation.
     */
    success = drtz_node_is_valid(txn->source_a);
    error |= (uint8_t)(success ^ 1U);

    /*
     * Precharge the destination node before gadget evaluation.
     */
    success = drtz_node_precharge(txn->destination);
    error |= (uint8_t)(success ^ 1U);

    /*
     * Select destination and operand using the same decision.
     */
    uint8_t use_swb = (uint8_t)(error != 0U);

    struct drtz_node *chosen_source = dr_ct_select_node(
        &swb.safe_source_a,
        txn->source_a,
        use_swb
    );

    struct drtz_node *selected_destination = dr_ct_select_node(
        &swb.safe_destination,
        txn->destination,
        use_swb
    );

    /*
     * Begin destination evaluation after successful precharge.
     */
    uint8_t execution_error = 0U;
    success = drtz_node_begin_evaluation(selected_destination);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Evaluate the NOT gate.
     */
    success = dr_not_gate(chosen_source, selected_destination);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Validate the evaluated destination without committing it.
     */
    success = drtz_node_validate_evaluated(selected_destination);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Authorize commit only when:
     * 1. The destination passed validation.
     * 2. No earlier execution-stage error occurred.
     */
    uint8_t commit_authorization = (uint8_t)(execution_error == 0U);

    /*
     * Commit the destination after successful evaluated-node validation.
     */
    success = drtz_node_commit(selected_destination, commit_authorization);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Propagate execution errors to the transaction.
     */
    error |= execution_error;

    return (uint8_t)(error == 0U);
}

/*
 * Execute one dual-rail RTZ AND/OR transaction.
 *
 * Responsibilities:
 *   - Validate transaction arguments and source nodes.
 *   - Initialize and verify the independent Safe Work Bank.
 *   - Precharge the actual destination.
 *   - Select the actual or fallback execution path.
 *   - Evaluate the selected AND/OR gate.
 *   - Validate and commit the selected destination.
 *   - Preserve all failures in the sticky transaction error.
 *
 * The Safe Work Bank provides independent known-safe operands
 * and a destination for fallback execution. A successful fallback
 * does not make the original transaction successful.
 *
 * Returns:
 *   1U: Actual transaction completed successfully.
 *   0U: Transaction or fallback execution failed.
 */
uint8_t drtz_dand_dor_txn(
    struct drtz_txn *txn,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *destination,
    enum drtz_gate_type gate
)
{
    /* Validate mandatory pointers. */
    if (txn == NULL ||
        source_a == NULL ||
        source_b == NULL ||
        destination == NULL ||
        destination == source_a ||
        destination == source_b) {
        return 0U;
    }

    if (gate != DRTZ_GATE_AND &&
        gate != DRTZ_GATE_OR) {
        return 0U;
    }

    /* Initialize the internal Safe Work Bank. */
    struct drtz_swb swb;
    uint8_t swb_init_ok = drtz_swb_init(&swb);

    if (swb_init_ok != 1U) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the sources and destination */
    txn->source_a = source_a;
    txn->source_b = source_b;
    txn->destination = destination;

    /*
     * Input Validation.
     */
    success = drtz_node_is_valid(txn->source_a);
    error |= (uint8_t)(success ^ 1U);

    success = drtz_node_is_valid(txn->source_b);
    error |= (uint8_t)(success ^ 1U);

    /*
     * Precharge the destination node before gadget evaluation.
     */
    success = drtz_node_precharge(txn->destination);
    error |= (uint8_t)(success ^ 1U);

    /*
     * Select destination and operands using the same decision.
     */
    uint8_t use_swb = (uint8_t)(error != 0U);

    struct drtz_node *choosen_source_a = dr_ct_select_node(
        &swb.safe_source_a,
        txn->source_a,
        use_swb
    );

    struct drtz_node *choosen_source_b = dr_ct_select_node(
        &swb.safe_source_b,
        txn->source_b,
        use_swb
    );

    struct drtz_node *selected_destination = dr_ct_select_node(
        &swb.safe_destination,
        txn->destination,
        use_swb
    );

    /*
     * Begin destination evaluation after successful precharge.
     */
    uint8_t execution_error = 0U;
    success = drtz_node_begin_evaluation(selected_destination);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Pass the sources through designated gate and output in selected destination.
     */
    if (gate == DRTZ_GATE_AND) {
        success = dr_and_gate(
            choosen_source_a,
            choosen_source_b,
            selected_destination
        );
    } else {
        success = dr_or_gate(
            choosen_source_a,
            choosen_source_b,
            selected_destination
        );
    }
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Validate the evaluated destination without committing it.
     */
    success = drtz_node_validate_evaluated(selected_destination);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Authorize commit only when:
     * 1. The destination passed validation.
     * 2. No earlier execution-stage error occurred.
     */
    uint8_t commit_authorization = (uint8_t)(execution_error == 0U);

    /*
     * Commit the destination after successful evaluated-node validation.
     */
    success = drtz_node_commit(selected_destination, commit_authorization);
    execution_error |= (uint8_t)(success ^ 1U);

    /*
     * Propagate execution errors to the transaction.
     */
    error |= execution_error;

    return (uint8_t)(error == 0U);
}
