/*
 * Safe Work Bank initialization for RTZ transactions.
 */
#include <stddef.h>
#include "swb.h"

/*
 * Initialize all SWB nodes.
 */
uint8_t drtz_swb_init(struct drtz_swb *swb)
{
    if (swb == NULL) {
        return 0U;
    }

    /* Initialize the sticky error */
    uint8_t error = 0U;

    /* Initialize the safe operands to logical zero. */
    drtz_node_init_zero(&swb->safe_source_a);
    drtz_node_init_zero(&swb->safe_source_b);

    /* Initialize the safe destination to spacer. */
    drtz_node_init_spacer(&swb->safe_destination);

    /* Validate the initialized nodes. */
    uint8_t source_a_ok = drtz_node_is_valid(&swb->safe_source_a);
    uint8_t source_b_ok = drtz_node_is_valid(&swb->safe_source_b);
    uint8_t destination_ok = drtz_node_is_spacer(&swb->safe_destination);

    error |= (uint8_t)(source_a_ok ^ 1U);
    error |= (uint8_t)(source_b_ok ^ 1U);
    error |= (uint8_t)(destination_ok ^ 1U);

    return (uint8_t)(error == 0U);
}
