#ifndef KYBER_AVX2_MASKED_POLY_H
#define KYBER_AVX2_MASKED_POLY_H

#include "masked.h"

/*
 * Namespace the masked polynomial operations.
 */
#define masked_poly_ntt KYBER_NAMESPACE(masked_poly_ntt)
#define masked_poly_invntt_tomont KYBER_NAMESPACE(masked_poly_invntt_tomont)
#define masked_poly_reduce KYBER_NAMESPACE(masked_poly_reduce)

/*
 * Apply the forward NTT independently to both shares.
 */
void masked_poly_ntt(masked_poly *r);

/*
 * Apply the inverse NTT independently to both shares.
 */
void masked_poly_invntt_tomont(masked_poly *r);

/*
 * Reduce both shares independently.
 */
void masked_poly_reduce(masked_poly *r);

#endif