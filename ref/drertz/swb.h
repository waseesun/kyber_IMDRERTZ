#ifndef DRTZ_SWB_H
#define DRTZ_SWB_H

#include <stdint.h>
#include "drtz_node.h"

/*
 * Safe Work Bank for DAND/DOR transactions.
 *
 * These nodes are independent of the transaction's actual
 * source and destination nodes.
 *
 * safe_source_a and safe_source_b:
 *     Known-safe dummy operands.
 *
 * safe_destination:
 *     Independent destination for fallback evaluation.
 */
struct drtz_swb {
    struct drtz_node safe_source_a;
    struct drtz_node safe_source_b;
    struct drtz_node safe_destination;
};

uint8_t drtz_swb_init(struct drtz_swb *swb);

#endif