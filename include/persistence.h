/* ============================================================================
 * persistence.h — M6 save / load  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Public API implemented in persistence.c.
 * Format: docs/SAVE_FORMAT.md (frozen on Day 1).
 * Shared types (Node, FSError) come from common.h.
 * ==========================================================================*/
#ifndef FSPA_PERSISTENCE_H
#define FSPA_PERSISTENCE_H

#include "common.h"

/* Save the whole tree in BFS order: parents always precede their children. */
FSError storage_save(const Node *root, const char *filepath);

/* Load a tree from file. On success *root_out is a NEW root owned by caller
 * (free with tree_free). */
FSError storage_load(Node **root_out, const char *filepath);

/* Descriptive aliases for callers that prefer the file name. */
#define persistence_save storage_save
#define persistence_load storage_load

#endif /* FSPA_PERSISTENCE_H */
