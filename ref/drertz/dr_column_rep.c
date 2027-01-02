/*
 * Dual-Rail Column Representation
 */
#include <stddef.h>
#include <stdint.h>
#include "drtz_txn.h"
#include "dr_column_rep.h"

/*
 * Initialize the multiplication column representation.
 *
 * Inputs:
 *   columns       : Column representation descriptor.
 *   matrix_row    : Number of arithmetic columns.
 *   matrix_column : Number of node slots per arithmetic column.
 *   storage       : Caller-owned RTZ node matrix.
 *   count_storage : Caller-owned occupancy array.
 *
 * Returns:
 *   1U on success.
 *   0U on invalid arguments.
 */
uint8_t dr_column_rep_init(
    struct dr_column_rep *column_rep,
    size_t matrix_row,
    size_t matrix_column,
    struct drtz_node storage[matrix_row][matrix_column],
    size_t count_storage[matrix_row]
)
{
    /* Validate mandatory arguments. */
    if (column_rep == NULL ||
        storage == NULL ||
        count_storage == NULL) {
        return 0U;
    }

    if (matrix_row == 0U || matrix_column == 0U) {
        return 0U;
    }

    column_rep->matrix_cells = storage;
    column_rep->matrix_row = matrix_row;
    column_rep->matrix_column = matrix_column;
    column_rep->count = count_storage;

    /* Initialize all column occupancies to zero. */
    for (size_t i = 0U; i < matrix_row; i++) {
        column_rep->count[i] = 0U;
    }

    /* Initialize all storage nodes to logical zero. */
    for (size_t i = 0U; i < matrix_row; i++) {
        for (size_t j = 0U; j < matrix_column; j++) {
            drtz_node_init_zero(&storage[i][j]);
        }
    }

    return 1U;
}

/*
 * Append an RTZ node to a multiplication column.
 *
 * Inputs:
 *   column_rep : Column representation descriptor.
 *   row        : Arithmetic row index.
 *   node      : RTZ node to append.
 *
 * Returns:
 *   1U on success.
 *   0U on invalid arguments or insufficient capacity.
 */
uint8_t dr_column_rep_append(
    struct dr_column_rep *column_rep,
    size_t row_idx,
    struct drtz_node *node
)
{
    /* Validate mandatory arguments. */
    if (column_rep == NULL || node == NULL) {
        return 0U;
    }

    /* Validate column index. */
    if (row_idx >= column_rep->matrix_row) {
        return 0U;
    }

    /* Check available matrix capacity. */
    if (column_rep->count[row_idx] >= column_rep->matrix_column) {
        return 0U;
    }

    /* Recover the matrix pointer. */
    struct drtz_node (*matrix_cells)[column_rep->matrix_column] = column_rep->matrix_cells;

    /* Initialize sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the trasaction */
    struct drtz_txn txn = {0};

    /* Copy the RTZ node in the next available slot. */
    success = drtz_cp_node_txn(
        &txn,
        node,
        &matrix_cells[row_idx][column_rep->count[row_idx]]
    );

    error |= (uint8_t)(success ^ 1U);

    column_rep->count[row_idx]++;

    return (uint8_t)(error == 0U);
}

/*
 * Retrieve an RTZ node from a multiplication column.
 *
 * Inputs:
 *   column_rep : Column representation descriptor.
 *   row        : Arithmetic row index.
 *   index     : Node position within the column.
 *   node      : Output RTZ node.
 *
 * Returns:
 *   1U on success.
 *   0U on invalid arguments or invalid index.
 */
uint8_t dr_column_rep_get(
    const struct dr_column_rep *column_rep,
    size_t row_idx,
    size_t index,
    struct drtz_node *node
)
{
    /* Validate mandatory arguments. */
    if (column_rep == NULL || node == NULL) {
        return 0U;
    }

    /* Validate row and node indices. */
    if (row_idx >= column_rep->matrix_row) {
        return 0U;
    }

    if (index >= column_rep->count[row_idx]) {
        return 0U;
    }

    /* Recover the matrix pointer. */
    struct drtz_node (*matrix_cells)[column_rep->matrix_column] = column_rep->matrix_cells;

    /* Initialize sticky error and success flag. */
    uint8_t error = 0U;
    uint8_t success;

    /* Initialize the trasaction */
    struct drtz_txn txn = {0};

    /* Retrieve the stored RTZ node. */
    success = drtz_cp_node_txn(
        &txn,
        &matrix_cells[row_idx][index],
        node
    );

    error |= (uint8_t)(success ^ 1U);

    return (uint8_t)(error == 0U);
}
