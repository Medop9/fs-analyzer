/* ============================================================================
 * operations.h — M2 file/directory operations  (OWNER: Member 2)
 * ----------------------------------------------------------------------------
 * Public API implemented in operations.c.
 * Shared types (Node, NodeType, FSError) come from common.h.
 * ==========================================================================*/
#ifndef FSPA_OPERATIONS_H
#define FSPA_OPERATIONS_H

#include "common.h"

/* Create + attach a node under `parent`. On success *out (if non-NULL) is the
 * new node. Validates: parent is dir, name non-empty, no '/', not "." / "..",
 * length < FS_NAME_MAX, no sibling clash. */
FSError ops_add(Node *parent, const char *name, NodeType type,
                const char *owner, const char *group, Node **out);

/* Delete `target` (and its whole subtree if a dir). Root cannot be deleted.
 * *deleted_count (if non-NULL) receives the number of nodes removed. */
FSError ops_delete(Node *target, int *deleted_count);

/* Rename in place. Root cannot be renamed. Same name rules as ops_add. */
FSError ops_rename(Node *target, const char *new_name);

/* Move `target` under `new_parent`.
 * Refuses: root, non-dir destination, moving a dir into itself or one of its
 * descendants (FS_ERR_IS_DESCENDANT), name clash in destination. */
FSError ops_move(Node *target, Node *new_parent);

/* Deep-copy `src` (with fresh ids) under `dst_parent`. Optional feature. */
FSError ops_copy_subtree(const Node *src, Node *dst_parent, Node **out);

#endif /* FSPA_OPERATIONS_H */
