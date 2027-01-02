/*
 * Dual-Rail Bit Validation
 */

#include "drbv.h"

/* Returns 1 if both rails are Boolean values (0 or 1), */
static uint8_t drb_rails_are_boolean(uint8_t rail0, uint8_t rail1)
{
    return (uint8_t)((rail0 | rail1) <= 1U);
}

/* Returns 1 if the rails form a valid complementary dual-rail */
uint8_t drb_is_valid(uint8_t rail0, uint8_t rail1)
{
    return (uint8_t)(
        drb_rails_are_boolean(rail0, rail1) &
        ((rail0 ^ rail1) == 1U)
    );
}

/* Returns 1 if both rails form the spacer state (00) */
uint8_t drb_is_spacer(uint8_t rail0, uint8_t rail1)
{
    return (uint8_t)(
        drb_rails_are_boolean(rail0, rail1) &
        ((rail0 | rail1) == 0U)
    );
}
