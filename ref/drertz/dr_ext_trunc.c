/*
 * Dual-Rail Word Extension and Truncation
 */
#include <stddef.h>
#include <stdint.h>
#include "drtz_txn.h"
#include "dr_ext_trunc.h"


/*
 * Validate common source/destination requirements.
 */
static uint8_t dr_ext_trunc_args_valid(
    const struct dr_word *src,
    const struct dr_word *dst
)
{
    if (src == NULL || dst == NULL) {
        return 0U;
    }

    if (dr_word_is_valid(src) != 1U ||
        dr_word_is_valid(dst) != 1U) {
        return 0U;
    }

    return 1U;
}

/*
 * Unsigned zero extension.
 *
 * Requirements:
 *   - Source and destination are unsigned.
 *   - Destination width is strictly greater.
 *   - Both descriptors declare the same numeric range.
 *   - Destination storage is independently initialized.
 *
 * Result:
 *   dst[i] = src[i]       for i < src->width
 *   dst[i] = encoded zero for i >= src->width
 */
uint8_t dr_zero_extend(
    const struct dr_word *src,
    struct dr_word *dst
)
{
    /* Validate public arguments before using their metadata. */
    if (dr_ext_trunc_args_valid(src, dst) != 1U) {
        return 0U;
    }

    if (src->signedness != DR_WORD_UNSIGNED ||
        dst->signedness != DR_WORD_UNSIGNED) {
        return 0U;
    }

    if (dst->width <= src->width) {
        return 0U;
    }

    /* Initialize the sticky error and success flag */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /* Initialize logical 0 bit */
    struct drtz_node encoded_zero;

    /* Initialize an encoded zero source for the upper bits. */
    drtz_node_init_zero(&encoded_zero);

    /* Copy the existing source bits. */
    for (size_t i = 0U; i < src->width; i++) {
        success = drtz_cp_node_txn(
            &txn,
            &src->bits[i],
            &dst->bits[i]
        );

        error |= (uint8_t)(success ^ 1U);
    }

    /* Fill the extended upper positions with encoded zero. */
    for (size_t i = src->width; i < dst->width; i++) {
        success = drtz_cp_node_txn(
            &txn,
            &encoded_zero,
            &dst->bits[i]
        );

        error |= (uint8_t)(success ^ 1U);
    }

    return (uint8_t)(error == 0U);
}

/*
 * Signed sign extension.
 *
 * Requirements:
 *   - Source and destination are signed.
 *   - Destination width is strictly greater.
 *   - Both descriptors declare the same numeric range.
 *   - Destination storage is independently initialized.
 *
 * Result:
 *   dst[i] = src[i]             for i < src->width
 *   dst[i] = src[src->width-1]  for i >= src->width
 */
uint8_t dr_sign_extend(
    const struct dr_word *src,
    struct dr_word *dst
)
{
    /* Validate public arguments before using their metadata. */
    if (dr_ext_trunc_args_valid(src, dst) != 1U) {
        return 0U;
    }

    if (src->signedness != DR_WORD_SIGNED ||
        dst->signedness != DR_WORD_SIGNED) {
        return 0U;
    }

    if (dst->width <= src->width) {
        return 0U;
    }

    /* Initialize the sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /* Identify the source sign bit. */
    struct drtz_node *sign_bit = &src->bits[src->width - 1U];

    /* Copy the existing source bits. */
    for (size_t i = 0U; i < src->width; i++) {
        success = drtz_cp_node_txn(
            &txn,
            &src->bits[i],
            &dst->bits[i]
        );

        error |= (uint8_t)(success ^ 1U);
    }

    /* Replicate the encoded sign bit into upper positions. */
    for (size_t i = src->width; i < dst->width; i++) {
        success = drtz_cp_node_txn(
            &txn,
            sign_bit,
            &dst->bits[i]
        );

        error |= (uint8_t)(success ^ 1U);
    }

    return (uint8_t)(error == 0U);
}

/*
 * Explicit truncation.
 *
 * Requirements:
 *   - Source and destination have identical signedness.
 *   - Destination width is strictly smaller.
 *   - Both descriptors declare the same numeric range.
 *   - Destination storage is independently initialized.
 *
 * Result:
 *   dst[i] = src[i] for every destination bit.
 */
uint8_t dr_truncate(
    const struct dr_word *src,
    struct dr_word *dst
)
{
    /* Validate public arguments before using their metadata. */
    if (dr_ext_trunc_args_valid(src, dst) != 1U) {
        return 0U;
    }

    if (src->signedness != dst->signedness) {
        return 0U;
    }

    if (dst->width >= src->width) {
        return 0U;
    }

    /* Initialize the sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the reusable transaction. */
    struct drtz_txn txn = {0};

    /* Copy the retained least-significant bits. */
    for (size_t i = 0U; i < dst->width; i++) {
        success = drtz_cp_node_txn(
            &txn,
            &src->bits[i],
            &dst->bits[i]
        );

        error |= (uint8_t)(success ^ 1U);
    }

    return (uint8_t)(error == 0U);
}