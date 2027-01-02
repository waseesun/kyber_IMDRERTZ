/*
 * Dual-Rail Column Representation Compressor (Dadda Tree)
 */
#include <stddef.h>
#include <stdint.h>
#include "drtz_node.h"
#include "drtz_txn.h"
#include "dr_fadder.h"
#include "dr_hadder.h"
#include "dr_compressor.h"

/*
 * Calculate the Dadda compression stage targets.
 *
 * Inputs:
 *   max_height   - Maximum initial column height.
 *   targets      - Storage for the stage targets.
 *   capacity     - Available target storage.
 *
 * Outputs:
 *   target_count - Number of generated stage targets.
 *
 * Returns:
 *   1U: Target calculation succeeded.
 *   0U: Invalid arguments or insufficient storage.
 */
static uint8_t dr_dadda_targets(
    size_t max_height,
    size_t targets[],
    size_t capacity,
    size_t *target_count
)
{
    if (max_height == 0U ||
        targets == NULL ||
        capacity == 0U ||
        target_count == NULL) {
        return 0U;
    }

    /* Generate ascending Dadda targets below max_height. */
    size_t current = 2U;

    while (current < max_height) {
        if (*target_count >= capacity) {
            return 0U;
        }

        targets[*target_count] = current;
        (*target_count)++;

        current += current / 2U;
    }

    /* Reverse targets into descending stage order. */
    for (size_t i = 0U; i < *target_count / 2U; i++) {
        size_t temp = targets[i];
        targets[i] = targets[*target_count - 1U - i];
        targets[*target_count - 1U - i] = temp;
    }

    return 1U;
}

/*
 * Execute one Dadda compression stage.
 *
 * Inputs:
 *   column_a - Source column representation.
 *   column_b - Destination column representation.
 *   target   - Maximum permitted column height.
 *   fadder   - Reusable full-adder transaction.
 *   hadder   - Reusable half-adder transaction.
 *
 * Returns:
 *   1U: Compression stage succeeded.
 *   0U: Compression stage failed.
 */
static uint8_t dr_dadda_stage(
    size_t target,
    struct dr_column_rep *column_a,
    struct dr_column_rep *column_b,
    struct dr_1b_fadder *fadder,
    struct dr_1b_hadder *hadder
)
{
    /* Initialize sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Access source and destination storage. */
    struct drtz_node (*storage_a)[column_a->matrix_column] = column_a->matrix_cells;
    struct drtz_node (*storage_b)[column_b->matrix_column] = column_b->matrix_cells;

    /* Initialize reusable transaction metadata. */
    struct drtz_txn txn = {0};

    /* Clear destination column occupancies. */
    for (size_t i = 0U; i < column_b->matrix_row; i++) {
        column_b->count[i] = 0U;
    }

    /* Process columns from least significant to most significant. */
    for (size_t i = 0U; i < column_a->matrix_row; i++) {
        /* Collect and copy nodes when the column is already within target. */
        if (column_a->count[i] + column_b->count[i] <= target) {
            for (size_t j = 0U; j < column_a->count[i]; j++) {
                success = drtz_cp_node_txn(
                    &txn,
                    &storage_a[i][j],
                    &storage_b[i][column_b->count[i]]
                );

                error |= (uint8_t)(success ^ 1U);
                column_b->count[i]++;
            }
        } else {
            struct drtz_node work[2U * column_a->matrix_column];
            size_t work_count = 0U;

            /* Collect incoming carry nodes first. */
            for (size_t j = 0U; j < column_b->count[i]; j++) {
                drtz_node_init_zero(&work[work_count]);

                success = drtz_cp_node_txn(
                    &txn,
                    &storage_b[i][j],
                    &work[work_count]
                );

                error |= (uint8_t)(success ^ 1U);
                work_count++;
            }

            /* Collect original C4 nodes. */
            for (size_t j = 0U; j < column_a->count[i]; j++) {
                drtz_node_init_zero(&work[work_count]);

                success = drtz_cp_node_txn(
                    &txn,
                    &storage_a[i][j],
                    &work[work_count]
                );

                error |= (uint8_t)(success ^ 1U);
                work_count++;
            }

            /* Reset the destination count after collecting its incoming carries. */
            column_b->count[i] = 0U;

            /* Compress the current column until its height reaches the target. */
            while (work_count > target) {
                /* Initialize the sum and carry. */
                struct drtz_node sum;
                struct drtz_node carry;

                drtz_node_init_zero(&sum);
                drtz_node_init_zero(&carry);

                uint8_t processed_nodes;

                /* Select the adder based on the required height reduction. */
                if (work_count - target == 1U) {
                    processed_nodes = 2U;
                    success = dr_1b_hadder_txn(
                        hadder,
                        &work[0],
                        &work[1],
                        &sum,
                        &carry
                    );
                } else {
                    processed_nodes = 3U;
                    success = dr_1b_fadder_txn(
                        fadder,
                        &work[0],
                        &work[1],
                        &work[2],
                        &sum,
                        &carry
                    );
                }
                error |= (uint8_t)(success ^ 1U);

                /* Preserve the unconsumed nodes. */
                size_t remaining = work_count - processed_nodes;
                for (size_t j = 0U; j < remaining; j++) {
                    success = drtz_cp_node_txn(
                        &txn,
                        &work[j + processed_nodes],
                        &work[j]
                    );

                    error |= (uint8_t)(success ^ 1U);
                }

                /* Append the adder sum to the workspace. */
                success = drtz_cp_node_txn(
                    &txn,
                    &sum,
                    &work[remaining]
                );
                error |= (uint8_t)(success ^ 1U);

                /* Append the adder carry to the next column. */
                if (i + 1U < column_b->matrix_row &&
                    column_b->count[i + 1U] < column_b->matrix_column) {
                    success = drtz_cp_node_txn(
                        &txn,
                        &carry,
                        &storage_b[i + 1U][column_b->count[i + 1U]]
                    );
                    error |= (uint8_t)(success ^ 1U);
                    column_b->count[i + 1U]++;
                } else {
                    error |= 1U;
                }

                work_count = remaining + 1U;
            }

            /* Copy the compressed column into destination storage. */
            for (size_t j = 0U; j < work_count; j++) {
                success = drtz_cp_node_txn(
                    &txn,
                    &work[j],
                    &storage_b[i][j]
                );

                error |= (uint8_t)(success ^ 1U);
                column_b->count[i]++;
            }
        }
    }

    return (uint8_t)(error == 0U);
}

/*
 * Initialize the Dadda compressor workspace.
 *
 * Inputs:
 *   column_rep - Original partial-product column representation.
 *
 * Returns:
 *   1U: Input validation and workspace initialization succeeded.
 *   0U: Validation or initialization failed.
 */
uint8_t dr_compressor(
    struct dr_column_rep *column_rep
)
{
    /* Validate the original column representation. */
    if (column_rep == NULL ||
        column_rep->matrix_cells == NULL ||
        column_rep->count == NULL) {
        return 0U;
    }

    /* Retain the original representation as column A. */
    struct dr_column_rep *column_a = column_rep;

    /* Access the original column storage. */
    struct drtz_node (*storage_a)[column_a->matrix_column] = column_a->matrix_cells;

    /* Create the second column representation. */
    struct dr_column_rep column_b;
    struct drtz_node storage_b[column_a->matrix_row][column_a->matrix_column];
    size_t count_b[column_a->matrix_row];

    if (dr_column_rep_init(
            &column_b,
            column_a->matrix_row,
            column_a->matrix_column,
            storage_b,
            count_b
        ) != 1U) {
        return 0U;
    }

    /* Find the maximum column height in the matrix. */
    size_t max_height = 0U;
    for (size_t i = 0U; i < column_a->matrix_row; i++) {
        if (column_a->count[i] > max_height) {
            max_height = column_a->count[i];
        }
    }

    /* Calculate the Dadda stage targets. */
    size_t targets[column_a->matrix_column];
    size_t target_count = 0U;

    if (dr_dadda_targets(
            max_height,
            targets,
            column_a->matrix_column,
            &target_count
        ) != 1U) {
        return 0U;
    }

    /* Initialize reusable compressor transactions. */
    struct dr_1b_fadder fadder = {0};
    struct dr_1b_hadder hadder = {0};

    /* Initialize sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize reusable transaction metadata. */
    struct drtz_txn txn = {0};

    /* Execute the Dadda compression stages. */
    for (size_t i = 0U; i < target_count; i++) {
        if (i % 2U == 0U) {
            success = dr_dadda_stage(
                targets[i],
                column_a,
                &column_b,
                &fadder,
                &hadder
            );
            error |= (uint8_t)(success ^ 1U);
        } else {
            success = dr_dadda_stage(
                targets[i],
                &column_b,
                column_a,
                &fadder,
                &hadder
            );
            error |= (uint8_t)(success ^ 1U);
        }
    }

    /* Normalize final result location with a parity-matched full-matrix copy. */
    if (target_count % 2U != 0U) {
        /* Real copy: column B to caller-owned column A. */
        for (size_t i = 0U; i < column_a->matrix_row; i++) {
            for (size_t j = 0U; j < column_a->matrix_column; j++) {
                success = drtz_cp_node_txn(
                    &txn,
                    &storage_b[i][j],
                    &storage_a[i][j]
                );
                error |= (uint8_t)(success ^ 1U);
            }

            /* Update column A's logical column height. */
            column_a->count[i] = column_b.count[i];
        }
    } else {
        /* Dummy copy: column A to column B. */
        for (size_t i = 0U; i < column_a->matrix_row; i++) {
            for (size_t j = 0U; j < column_a->matrix_column; j++) {
                success = drtz_cp_node_txn(
                    &txn,
                    &storage_a[i][j],
                    &storage_b[i][j]
                );
                error |= (uint8_t)(success ^ 1U);
            }

            /* Dummy Update column B's logical column height. */
            column_b.count[i] = column_a->count[i];
        }
    }

    return (uint8_t)(error == 0U);
}