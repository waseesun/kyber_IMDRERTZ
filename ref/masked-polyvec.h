#ifndef MASKED_POLYVEC_H
#define MASKED_POLYVEC_H

#include "polyvec.h"
#include "masked-poly.h"

/*
 * Namespace the masked polynomial-vector operation.
 */
#define masked_polyvec_basemul_acc_montgomery KYBER_NAMESPACE(masked_polyvec_basemul_acc_montgomery)

/*
 * Multiply a public NTT-domain polynomial vector by
 * a two-share secret polynomial vector.
 *
 * Each share is multiplied and accumulated independently.
 *
 * The output contains two polynomial shares.
 */
void masked_polyvec_basemul_acc_montgomery(
    masked_poly *r,
    const polyvec *a,
    const masked_polyvec *b
);

#endif