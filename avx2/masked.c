#include <stdint.h>
#include <stddef.h>

#include "masked.h"
#include "randombytes.h"

/*
 * Compiler barrier to discourage reordering of share memory operations.
 * This is not a hardware or side-channel security barrier.
 */
static inline void compiler_barrier(void)
{
    __asm__ volatile("" ::: "memory");
}

/*
 * Buffered randomness state.
 */
typedef struct {
    uint8_t buf[128];
    size_t pos;
} rng_buf_t;

/*
 * Initialize the buffer as empty.
 */
static void rng_buf_init(rng_buf_t *rng)
{
    rng->pos = sizeof(rng->buf);
}

/*
 * Generate a branch-free coefficient in [0, KYBER_Q - 1] using Lemire's
 * multiply-shift reduction on a 32-bit random value.
 *
 * Modulo bias is bounded by KYBER_Q / 2^32 (~2^-20.3), which is negligible
 * in practice while avoiding data-dependent rejection loops.
 */
static uint16_t sample_uniform_q(rng_buf_t *rng)
{
    uint32_t r;

    if (rng->pos + 4 > sizeof(rng->buf)) {
        randombytes(rng->buf, sizeof(rng->buf));
        rng->pos = 0;
    }

    r =  (uint32_t)rng->buf[rng->pos]
      | ((uint32_t)rng->buf[rng->pos + 1] << 8)
      | ((uint32_t)rng->buf[rng->pos + 2] << 16)
      | ((uint32_t)rng->buf[rng->pos + 3] << 24);

    rng->pos += 4;

    return (uint16_t)(((uint64_t)r * KYBER_Q) >> 32);
}

/*
 * Add KYBER_Q if x is negative, without a conditional branch.
 *
 * Conversion to uint32_t is defined modulo 2^32.
 * This helper assumes x is within the signed 32-bit range.
 */
static int32_t add_q_if_negative(int32_t x)
{
    uint32_t negative = (uint32_t)x >> 31;
    return x + (int32_t)(negative * KYBER_Q);
}

/*
 * Convert an ordinary polynomial into two arithmetic shares.
 *
 * Invariant:
 * share[0][i] + share[1][i] = src[i] (mod KYBER_Q)
 */
void masked_poly_from_poly(masked_poly *dest, const poly *src)
{
    rng_buf_t rng;
    size_t i;

    rng_buf_init(&rng);

    /*
     * AVX2 vectorized Barrett reduction.
     * This uses reduce_avx() through poly_reduce().
     */
    poly reduced = *src;
    poly_reduce(&reduced);

    /*
     * Pass 1: Generate all first shares independently.
     */
    for (i = 0; i < KYBER_N; i++) {
        dest->share[0].coeffs[i] = (int16_t)sample_uniform_q(&rng);
    }

    compiler_barrier();

    /*
     * Pass 2: Generate complementary canonical shares.
     */
    for (i = 0; i < KYBER_N; i++) {
        int32_t value;
        int32_t first;
        int32_t second;

        /*
         * AVX2 poly_reduce() may return q.
         * Map [0,q] into [0,q-1].
         */
        value = reduced.coeffs[i];
        value -= KYBER_Q;
        value = add_q_if_negative(value);

        first = dest->share[0].coeffs[i];

        second = value - first;
        second = add_q_if_negative(second);

        dest->share[1].coeffs[i] = (int16_t)second;
    }

    compiler_barrier();
}

/*
 * Reconstruct an ordinary polynomial from its two shares.
 *
 * Intended for testing and the explicitly documented
 * recombination boundary.
 */
void masked_poly_unmask(poly *dest, const masked_poly *src)
{
    size_t i;

    for (i = 0; i < KYBER_N; i++) {
        int32_t sum;

        sum = (int32_t)src->share[0].coeffs[i]
            + (int32_t)src->share[1].coeffs[i];

        /*
         * Both shares are canonical, so sum is in
         * [0, 2 * KYBER_Q - 2].
         *
         * Subtract KYBER_Q once if necessary.
         */
        sum -= KYBER_Q;
        sum = add_q_if_negative(sum);

        dest->coeffs[i] = (int16_t)sum;
    }
}