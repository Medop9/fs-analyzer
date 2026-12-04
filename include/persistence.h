/* ============================================================================
 * persistence.h — M6 save / load  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Thin header over the storage_* functions declared in common.h, so the file
 * name matches the team's plan (persistence.c) without forking the contract.
 * Format: docs/SAVE_FORMAT.md (frozen on Day 1).
 * ==========================================================================*/
#ifndef FSPA_PERSISTENCE_H
#define FSPA_PERSISTENCE_H

#include "common.h"

/* Save the whole tree in BFS order: parents always precede their children. */
#define persistence_save storage_save

/* Load a file into a NEW tree. Caller owns *root_out (free with tree_free). */
#define persistence_load storage_load

#endif /* FSPA_PERSISTENCE_H */
