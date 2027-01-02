/*
* Dual Rail One Word Subtractor (Ripple/Kogge-Stone)
*/
#include <stddef.h>
#include <stdint.h>
#include "drtz_txn.h"
#include "dr_adv_gates.h"
#include "dr_ripple.h"
#include "dr_parallel_prefix.h"
#include "dr_sub.h"

/*
 * Dual-Rail Word Subtractor
 *
 * Performs fixed-width subtraction using two's-complement arithmetic.
 *
 * Computes:
 *
 *     DIFF = A + NOT(B) + 1  (mod 2^w)
 *
 * Outputs:
 *
 *     diff        : w-bit modular subtraction result
 *     carry_out   : Final carry from the two's-complement addition
 *     borrow_out  : NOT(carry_out), representing unsigned borrow
 *     overflow_out: Signed subtraction overflow
 *
 * Signed overflow is calculated as:
 *
 *     V = (A_sign XOR B_sign) AND (A_sign XOR DIFF_sign)
 *
 * Notes:
 *
 *     - DIFF contains the low w bits of the subtraction.
 *     - carry_out is retained separately.
 *     - borrow_out is meaningful for unsigned subtraction.
 *     - overflow_out is meaningful for signed subtraction.
 *
 * Returns:
 *
 *     1U: All required transactions completed successfully.
 *     0U: Invalid arguments or transaction failure.
 */
uint8_t dr_sub(
    struct dr_word *a,
    struct dr_word *b,
    struct dr_word *diff,
    struct drtz_node *carry_out,
    struct drtz_node *borrow_out,
    struct drtz_node *overflow_out,
    enum dr_sub_algorithm algorithm
)
{
    /* Validate public arguments before using their metadata. */
    if (a == NULL || b == NULL ||
        diff == NULL || carry_out == NULL ||
        borrow_out == NULL || overflow_out == NULL) {
        return 0U;
    }

    if (carry_out == borrow_out ||
        carry_out == overflow_out ||
        borrow_out == overflow_out) {
        return 0U;
    }

    if (dr_word_is_valid(a) != 1U ||
        dr_word_is_valid(b) != 1U ||
        dr_word_is_valid(diff) != 1U) {
        return 0U;
    }

    if (a->width != b->width ||
        a->width != diff->width) {
        return 0U;
    }

    if (a->signedness != b->signedness ||
        a->signedness != diff->signedness) {
        return 0U;
    }

    if (algorithm != DR_SUB_RIPPLE &&
        algorithm != DR_SUB_PARALLEL_PREFIX) {
        return 0U;
    }

    /* Initialize the Complementary word. */
    struct dr_word not_b = {0};
    struct drtz_node complement_bits[diff->width];

    int64_t range_min;
    int64_t range_max;

    if (b->signedness == DR_WORD_UNSIGNED) {
        range_min = 0;
        range_max = (int64_t)((UINT64_C(1) << b->width) - UINT64_C(1));
    } else {
        range_min =-(INT64_C(1) << (b->width - 1U));
        range_max =(INT64_C(1) << (b->width - 1U)) - INT64_C(1);
    }

    if (dr_word_init(
            &not_b,
            complement_bits,
            diff->width,
            b->signedness,
            range_min,
            range_max
        ) != 1U) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /* Intiialize the carry one node */
    struct drtz_node carry_one;

    /* Initialize carry node to valid states */
    drtz_node_init_one(&carry_one);

    /*
     * Complement every bit of B using the existing DNOT transaction
     */
    for (size_t i = 0U; i < b->width; i++) {
        success = drtz_dnot_txn(
            &txn,
            &b->bits[i],
            &complement_bits[i]
        );
        error |= (uint8_t)(success ^ 1U);
    }

    /*
     * DIFF = [A + NOT(B) + carry_one] mod 2^w.
     * Adders already does the mod part so no additional mod op required
     */
    if (algorithm == DR_SUB_RIPPLE) {
        success = dr_ripple(
            a,
            &not_b,
            diff,
            &carry_one,
            carry_out
        );
    } else {
        success = dr_parallel_prefix(
            a,
            &not_b,
            diff,
            &carry_one,
            carry_out
        );
    }
    error |= (uint8_t)(success ^ 1U);

    /*
     * BORROW = NOT(CARRY_OUT)
     */
    success = drtz_dnot_txn(
        &txn,
        carry_out,
        borrow_out
    );
    error |= (uint8_t)(success ^ 1U);

    /*
     * OVERFLOW = (A_sign XOR B_sign) AND (A_sign XOR diff_sign)
     */
    /* Temporary nodes for XOR results. */
    struct drtz_node xor_ab;
    struct drtz_node xor_ad;

    drtz_node_init_zero(&xor_ab);
    drtz_node_init_zero(&xor_ad);

    /* Reusable DXOR transaction context. */
    struct dr_dxor xor_txn = {0};

    /*
     * First XOR:
     * xor_ab = A_sign XOR B_sign.
     */
    success = drtz_xor_txn(
        &xor_txn,
        &a->bits[a->width - 1U],
        &b->bits[b->width - 1U],
        &xor_ab
    );
    error |= (uint8_t)(success ^ 1U);

    /*
     * Second XOR:
     * xor_ad = A_sign XOR diff_sign.
     */
    success = drtz_xor_txn(
        &xor_txn,
        &a->bits[a->width - 1U],
        &diff->bits[diff->width - 1U],
        &xor_ad
    );
    error |= (uint8_t)(success ^ 1U);

    /*
     * Final AND:
     * overflow_out = xor_ab AND xor_ad.
     */
    success = drtz_dand_dor_txn(
        &txn,
        &xor_ab,
        &xor_ad,
        overflow_out,
        DRTZ_GATE_AND
    );
    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}
