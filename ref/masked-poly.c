#include "masked-poly.h"
#include "poly.h"

/*
 * Compiler barrier to discourage reordering of share memory operations.
 * This is not a hardware or side-channel security barrier.
 */
static inline void compiler_barrier(void)
{
    __asm__ volatile("" ::: "memory");
}

/*
 * Apply the forward NTT independently to each share.
 *
 * Each share is transformed and reduced separately.
 */
void masked_poly_ntt(masked_poly *r)
{
    unsigned int i;

    for (i = 0; i < MASKING_N; i++) {
        poly_ntt(&r->share[i]);
        compiler_barrier();
    }
}

/*
 * Apply the inverse NTT independently to each share.
 */
void masked_poly_invntt_tomont(masked_poly *r)
{
    unsigned int i;

    for (i = 0; i < MASKING_N; i++) {
        poly_invntt_tomont(&r->share[i]);
        compiler_barrier();
    }
}

/*
 * Reduce each share independently.
 */
void masked_poly_reduce(masked_poly *r)
{
    unsigned int i;

    for (i = 0; i < MASKING_N; i++) {
        poly_reduce(&r->share[i]);
        compiler_barrier();
    }
}
