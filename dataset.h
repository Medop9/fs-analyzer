/* ============================================================================
 * dataset.h — M6 dataset generation  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * dataset_generate() is declared in common.h (it is part of the M6 section of
 * the contract). This header exists so every module file has a matching .h as
 * the project rules require, and is where M6-only helpers can grow later.
 * ==========================================================================*/
#ifndef FSPA_DATASET_H
#define FSPA_DATASET_H

#include "common.h"

/* Convenience wrapper: wipe the current tree, create a fresh "/" root and
 * generate `n` nodes with the given shape. Returns the new root or NULL.
 * (Used by the toolbar buttons; keeps gui.c free of pointer juggling.) */
Node *dataset_new_tree(int n, DatasetShape shape, unsigned seed);

#endif /* FSPA_DATASET_H */
