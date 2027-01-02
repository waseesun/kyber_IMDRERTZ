#ifndef KYBER_AVX2_MASKED_POLYVEC_H
#define KYBER_AVX2_MASKED_POLYVEC_H

#include "masked.h"
#include "polyvec.h"

/*
 * Namespace the masked polynomial-vector operation.
 */
#define masked_polyvec_basemul_acc_montgomery \
        KYBER_NAMESPACE(masked_polyvec_basemul_acc_montgomery)

/*
 * Multiply the public polynomial vector by each secret share
 * and accumulate the results independently.
 *
 * The bounded secret share must be the first operand of
 * poly_basemul_montgomery().
 */
void masked_polyvec_basemul_acc_montgomery(
    masked_poly *r,
    const masked_polyvec *a,
    const polyvec *b
);

#endif