/*
* Dual Rail Return to Zero Transitions
*/
#include <stddef.h>
#include "drbv.h"
#include "drtz_node.h"

/*
 * Either gives 0 or returns the faulty bit branchlessly
 */
static uint8_t drtz_ct_select_u8(
    uint8_t when_true,
    uint8_t when_false,
    uint8_t condition
)
{
    uint32_t mask = 0U - (uint32_t)(condition & 1U);

    return (uint8_t)(
        ((uint32_t)when_true & mask) |
        ((uint32_t)when_false & ~mask)
    );
}

/*
 * Either gives expected phase or faulty phase branchlessly
 */
static enum drtz_phase drtz_ct_select_phase(
    enum drtz_phase when_true,
    enum drtz_phase when_false,
    uint8_t condition
)
{
    uint32_t mask = 0U - (uint32_t)(condition & 1U);

    return (enum drtz_phase)(
        ((uint32_t)when_true & mask) |
        ((uint32_t)when_false & ~mask)
    );
}

/* Initialize a node to the logical spacer state (00, SPACER). */
void drtz_node_init_spacer(struct drtz_node *node)
{
    if (node == NULL) {
        return;
    }

    node->rail0 = 0;
    node->rail1 = 0;

    COMPILER_BARRIER();

    node->phase = DRTZ_PHASE_SPACER;
}

/* Initialize a node to the valid state (01). */
void drtz_node_init_zero(struct drtz_node *node)
{
    if (node == NULL) {
        return;
    }

    node->rail0 = 0;
    node->rail1 = 1;

    COMPILER_BARRIER();

    node->phase = DRTZ_PHASE_VALID;
}

/* Initialize a node to the valid state (10). */
void drtz_node_init_one(struct drtz_node *node)
{
    if (node == NULL) {
        return;
    }

    node->rail0 = 1;
    node->rail1 = 0;

    COMPILER_BARRIER();

    node->phase = DRTZ_PHASE_VALID;
}

/*
 * Check whether a node is committed-valid.
 *
 * A node is valid only when:
 * 1. Its phase is DRTZ_PHASE_VALID.
 * 2. Its two rails form a valid complementary pair.
 *
 * This function does not modify the node.
 */
uint8_t drtz_node_is_valid(const struct drtz_node *node)
{
    uint8_t phase_valid;
    uint8_t rails_valid;

    if (node == NULL) {
        return 0;
    }

    COMPILER_BARRIER();

    phase_valid = (uint8_t)(node->phase == DRTZ_PHASE_VALID);
    rails_valid = drb_is_valid(node->rail0, node->rail1);

    COMPILER_BARRIER();

    return (uint8_t)(phase_valid & rails_valid);
}

/*
 * Check whether a node is in spacer.
 *
 * A node is valid only when:
 * 1. Its phase is DRTZ_PHASE_SPACER.
 * 2. Its two rails are 00.
 *
 * This function does not modify the node.
 */
uint8_t drtz_node_is_spacer(const struct drtz_node *node)
{
    uint8_t phase_valid;
    uint8_t rails_valid;

    if (node == NULL) {
        return 0;
    }

    COMPILER_BARRIER();

    phase_valid = (uint8_t)(node->phase == DRTZ_PHASE_SPACER);
    rails_valid = drb_is_spacer(node->rail0, node->rail1);

    COMPILER_BARRIER();

    return (uint8_t)(phase_valid & rails_valid);
}


/* Precharge a committed-valid node back to spacer (00, SPACER). */
uint8_t drtz_node_precharge(struct drtz_node *node)
{
    uint8_t phase_valid;
    uint8_t rails_valid;
    uint8_t transition_ok;

    if (node == NULL) {
        return 0;
    }

    phase_valid =(uint8_t)(node->phase == DRTZ_PHASE_VALID);
    rails_valid = drb_is_valid(node->rail0, node->rail1);
    transition_ok = (uint8_t)(phase_valid & rails_valid);

    /*
     * Clear rails only when the pair is valid.
     * Preserve malformed rails when validation fails.
     */
    node->rail0 = drtz_ct_select_u8(0U, node->rail0, transition_ok);
    node->rail1 = drtz_ct_select_u8(0U, node->rail1, transition_ok);

    COMPILER_BARRIER();

    node->phase = drtz_ct_select_phase(
        DRTZ_PHASE_SPACER,
        DRTZ_PHASE_FAULT,
        transition_ok
    );

    return transition_ok;
}

/* Begin evaluation from a verified spacer state. */
uint8_t drtz_node_begin_evaluation(struct drtz_node *node)
{
    uint8_t phase_valid;
    uint8_t spacer_valid;
    uint8_t transition_ok;

    if (node == NULL) {
        return 0;
    }

    phase_valid = (uint8_t)(node->phase == DRTZ_PHASE_SPACER);
    spacer_valid = drb_is_spacer(node->rail0, node->rail1);
    transition_ok = (uint8_t)(phase_valid & spacer_valid);

    COMPILER_BARRIER();

    node->phase = drtz_ct_select_phase(
        DRTZ_PHASE_EVALUATING,
        DRTZ_PHASE_FAULT,
        transition_ok
    );

    return transition_ok;
}

/*
 * Validate the completed rail pair of an EVALUATING node.
 *
 * Successful validation does not commit the node.
 * The node remains EVALUATING until the transaction-level
 * commit checks have succeeded.
 */
uint8_t drtz_node_validate_evaluated(struct drtz_node *node)
{
    uint8_t phase_valid;
    uint8_t rails_valid;
    uint8_t transition_ok;

    if (node == NULL) {
        return 0;
    }

    phase_valid = (uint8_t)(node->phase == DRTZ_PHASE_EVALUATING);
    rails_valid = drb_is_valid(node->rail0, node->rail1);
    transition_ok = (uint8_t)(phase_valid & rails_valid);

    COMPILER_BARRIER();

    node->phase = drtz_ct_select_phase(
        DRTZ_PHASE_EVALUATING,
        DRTZ_PHASE_FAULT,
        transition_ok
    );

    return transition_ok;
}

/*
 * Commit an evaluated node only when transaction-level
 * checks have authorized the commit.
 *
 * Node validation alone is not sufficient authorization.
 */
uint8_t drtz_node_commit(
    struct drtz_node *node,
    uint8_t commit_authorized
)
{
    uint8_t phase_valid;
    uint8_t rails_valid;
    uint8_t authorization_valid;
    uint8_t commit_ok;

    if (node == NULL) {
        return 0;
    }

    phase_valid = (uint8_t)(node->phase == DRTZ_PHASE_EVALUATING);
    rails_valid = drb_is_valid(node->rail0, node->rail1);
    authorization_valid = (uint8_t)(commit_authorized == 1U);
    commit_ok = (uint8_t)(phase_valid & rails_valid & authorization_valid);

    COMPILER_BARRIER();

    node->phase = drtz_ct_select_phase(
        DRTZ_PHASE_VALID,
        DRTZ_PHASE_FAULT,
        commit_ok
    );

    return commit_ok;
}