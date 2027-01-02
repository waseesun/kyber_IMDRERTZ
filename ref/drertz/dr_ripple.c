/*
* Dual Rail One Word Ripple Adder
*/
#include <stddef.h>
#include <stdint.h>
#include "dr_fadder.h"
#include "dr_ripple.h"

/*
 * Computes:
 *
 *     sum = A + B + carry_in
 *
 * The final carry is retained separately in carry_out.
 */
uint8_t dr_ripple(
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

    /* Initialize the reusable full adder transaction. */
    struct dr_1b_fadder fadder = {0};

    /* Initialize the reusable source_c and dest_k of fadder. */
    struct drtz_node *current_carry_c;
    struct drtz_node *next_carry_k;

    /*
     * Initialize two independent temporary valid carry nodes.
     */
    struct drtz_node carry_tmp[2];
    drtz_node_init_zero(&carry_tmp[0]);
    drtz_node_init_zero(&carry_tmp[1]);

    /*
     * Process from least significant to most significant bit.
     */
    for (size_t i = 0U; i < a->width; i++) {
        if (i == 0U) {
            current_carry_c = carry_in;
        } else {
            current_carry_c = &carry_tmp[(i - 1U) & 1U];
        }

        if (i == (a->width - 1U)) {
            next_carry_k = carry_out;
        } else {
            next_carry_k = &carry_tmp[i & 1U];
        }

        /*
         * (S_i, C_(i+1)) = FA(A_i, B_i, C_i)
         */
        success = dr_1b_fadder_txn(
            &fadder,
            &a->bits[i],
            &b->bits[i],
            current_carry_c,
            &sum->bits[i],
            next_carry_k
        );
        error |= (uint8_t)(success ^ 1U);
    }

    return (uint8_t)(error == 0U);
}
