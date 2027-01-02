#ifndef MASKED_H
#define MASKED_H

#include "poly.h"

/* Initial prototype uses exactly two arithmetic shares. */
#ifndef MASKING_N
#define MASKING_N 2
#endif

#if MASKING_N != 2
#error "This prototype currently supports exactly two shares"
#endif

/*
 * Two-share arithmetic representation of one polynomial.
 *
 * For every coefficient:
 * original = share[0] + share[1] (mod KYBER_Q)
 */
typedef struct {
    poly share[MASKING_N];
} masked_poly;

/*
 * Vector of KYBER_K independently masked polynomials.
 */
typedef struct {
    masked_poly vec[KYBER_K];
} masked_polyvec;

/*
 * Namespace the public masking functions using Kyber's
 * existing namespace convention.
 */
#define masked_poly_from_poly KYBER_NAMESPACE(masked_poly_from_poly)
#define masked_poly_unmask KYBER_NAMESPACE(masked_poly_unmask)

/*
 * Convert an ordinary polynomial into two arithmetic shares.
 */
void masked_poly_from_poly(masked_poly *dest, const poly *src);

/*
 * Reconstruct an ordinary polynomial from its two shares.
 * Intended for testing and explicitly documented recombination.
 */
void masked_poly_unmask(poly *dest, const masked_poly *src);

#endif
