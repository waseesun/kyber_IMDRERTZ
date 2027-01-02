/*
* Dual Rail Logical Gates
*/
#include "dr_base_gates.h"

/*
 * Dual-rail NOT gate.
 *
 * Input:
 *   a->rail0, a->rail1
 *
 * Output:
 *   y->rail0 = a->rail1
 *   y->rail1 = a->rail0
 *
 * Preconditions:
 *   - Source node has already passed transaction admission.
 *   - Destination node is already in EVALUATING phase.
 *   - Source and destination are distinct nodes.
 *
 * The transaction layer owns lifecycle validation and commit.
 */
uint8_t dr_not_gate(
    const struct drtz_node *a,
    struct drtz_node *y
)
{
    y->rail0 = a->rail1;
    y->rail1 = a->rail0;

    return 1U;
}

/*
 * Dual-rail AND gate.
 *
 * Input:
 *   a->rail0, a->rail1
 *   b->rail0, b->rail1
 *
 * Output:
 *   y->rail0 = a->rail0 & b->rail0
 *   y->rail1 = a->rail1 | b->rail1
 *
 * Preconditions:
 *   - Both source nodes passed transaction admission.
 *   - Destination node is in EVALUATING phase.
 *   - Destination is distinct from both sources.
 *
 * The transaction layer owns lifecycle validation and commit.
 */
uint8_t dr_and_gate(
    const struct drtz_node *a,
    const struct drtz_node *b,
    struct drtz_node *y
)
{
    y->rail0 = (uint8_t)(a->rail0 & b->rail0);
    y->rail1 = (uint8_t)(a->rail1 | b->rail1);

    return 1U;
}

/*
 * Dual-rail OR gate.
 *
 * Input:
 *   a->rail0, a->rail1
 *   b->rail0, b->rail1
 *
 * Output:
 *   y->rail0 = a->rail0 | b->rail0
 *   y->rail1 = a->rail1 & b->rail1
 *
 * Preconditions:
 *   - Both source nodes passed transaction admission.
 *   - Destination node is already in EVALUATING phase.
 *   - Destination is distinct from both sources.
 *
 * The transaction layer owns lifecycle validation and commit.
 */
uint8_t dr_or_gate(
    const struct drtz_node *a,
    const struct drtz_node *b,
    struct drtz_node *y
)
{
    y->rail0 = (uint8_t)(a->rail0 | b->rail0);
    y->rail1 = (uint8_t)(a->rail1 & b->rail1);

    return 1U;
}
