#ifndef DRTZ_TXN_H
#define DRTZ_TXN_H

#include "drtz_node.h"

enum drtz_gate_type {
    DRTZ_GATE_NOT = 0,
    DRTZ_GATE_AND,
    DRTZ_GATE_OR
};

/*
 * Metadata for one complete RTZ transaction.
 */
struct drtz_txn {
    struct drtz_node *source_a;
    struct drtz_node *source_b;
    struct drtz_node *destination;
};

uint8_t drtz_cp_node_txn(
    struct drtz_txn *txn,
    struct drtz_node *source,
    struct drtz_node *destination
);

uint8_t drtz_dnot_txn(
    struct drtz_txn *txn,
    struct drtz_node *source,
    struct drtz_node *destination
);

uint8_t drtz_dand_dor_txn(
    struct drtz_txn *txn,
    struct drtz_node *source_a,
    struct drtz_node *source_b,
    struct drtz_node *destination,
    enum drtz_gate_type gate
);

#endif