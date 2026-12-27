/* ============================================================================
 * dataset.h — M6 dataset generation  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Public API implemented in dataset.c: deterministic tree generators.
 * Shared types (Node, FSError) come from common.h.
 * ==========================================================================*/
#ifndef FSPA_DATASET_H
#define FSPA_DATASET_H

#include "common.h"

typedef enum {
    SHAPE_SHALLOW_WIDE = 0,   /* few levels, many children (fan-out)        */
    SHAPE_DEEP_NARROW,        /* long chain, few children per level         */
    SHAPE_RANDOM              /* pseudo-random mixture                      */
} DatasetShape;

/* Populate an EMPTY tree rooted at `root` with approximately `node_count`
 * nodes (root included). Deterministic for a given seed. */
FSError dataset_generate(Node *root, int node_count, DatasetShape shape,
                         unsigned seed);

/* Convenience wrapper: wipe the current tree, create a fresh "/" root and
 * generate `n` nodes with the given shape. Returns the new root or NULL.
 * (Used by the toolbar buttons; keeps gui.c free of pointer juggling.) */
Node *dataset_new_tree(int n, DatasetShape shape, unsigned seed);

#endif /* FSPA_DATASET_H */
