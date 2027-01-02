#ifndef DRTZ_NODE_H
#define DRTZ_NODE_H

#include <stdint.h>

/*
 * Compiler ordering barrier for RTZ memory operations.
 *
 * This is a compiler barrier, not a CPU fence.
 * It does not prove physical register clearing, transistor-level
 * precharge, or constant power.
 */
#if defined(__GNUC__) || defined(__clang__)
#define COMPILER_BARRIER() \
    __asm__ __volatile__("" ::: "memory")
#else
#error "RTZ implementation requires a compiler with GNU-style memory barriers"
#endif

/* Phases one dual-rail RTZ node. */
enum drtz_phase {
    DRTZ_PHASE_SPACER = 0,
    DRTZ_PHASE_EVALUATING,
    DRTZ_PHASE_VALID,
    DRTZ_PHASE_FAULT
};

/*
 * One logical bit represented by two rails and explicit lifecycle state.
 * The rail fields are expected to contain only 0 or 1.
 */
struct drtz_node {
    uint8_t rail0;
    uint8_t rail1;
    enum drtz_phase phase;
};


void drtz_node_init_spacer(struct drtz_node *node);
void drtz_node_init_zero(struct drtz_node *node);
void drtz_node_init_one(struct drtz_node *node);
uint8_t drtz_node_is_valid(const struct drtz_node *node);
uint8_t drtz_node_is_spacer(const struct drtz_node *node);
uint8_t drtz_node_precharge(struct drtz_node *node);
uint8_t drtz_node_begin_evaluation(struct drtz_node *node);
uint8_t drtz_node_validate_evaluated(struct drtz_node *node);
uint8_t drtz_node_commit(struct drtz_node *node, uint8_t commit_authorized);

#endif