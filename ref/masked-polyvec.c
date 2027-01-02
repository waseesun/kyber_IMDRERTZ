#include <stddef.h>

#include "masked-polyvec.h"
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
 * Best-effort wipe that the compiler will not optimize away. 
 */
static void zeroize_poly(poly *p)
{
    volatile int16_t *v = p->coeffs;
    for (size_t i = 0; i < KYBER_N; i++) {
        v[i] = 0;
    }
    compiler_barrier();
}

/*
 * Multiply a public polynomial vector by each share
 * of a masked secret polynomial vector.
 *
 * Accumulation is performed independently per share.
 */
void masked_polyvec_basemul_acc_montgomery(
    masked_poly *r,
    const polyvec *a,
    const masked_polyvec *b)
{
    unsigned int share;
    unsigned int i;
    poly product;

    for (share = 0; share < MASKING_N; share++) {

        /* First polynomial multiplication initializes the share. */
        poly_basemul_montgomery(
            &r->share[share],
            &a->vec[0],
            &b->vec[0].share[share]
        );

        /* Accumulate the remaining KYBER_K products. */
        for (i = 1; i < KYBER_K; i++) {
            poly_basemul_montgomery(
                &product,
                &a->vec[i],
                &b->vec[i].share[share]
            );

            poly_add(
                &r->share[share],
                &r->share[share],
                &product
            );
        }

        /* Reduce this share independently. */
        poly_reduce(&r->share[share]);

        /* Clear temporary buffer and separate share executions. */
        zeroize_poly(&product);
    }
}
