/* ============================================================================
 * tree.h — M1 tree data structure  (OWNER: Member 1)
 * ----------------------------------------------------------------------------
 * Public API implemented in tree.c: the in-memory Node tree storage.
 * Shared types (Node, NodeType, FSError) come from common.h.
 * ==========================================================================*/
#ifndef FSPA_TREE_H
#define FSPA_TREE_H

#include "common.h"

/* Human-readable description of an error code. */
const char *fs_error_string(FSError err);

/* Create a detached node (no parent yet). Returns NULL on invalid args/oom.
 * `name` may be NULL only for the root (callers pass "/" explicitly). */
Node  *tree_create_node(const char *name, NodeType type,
                        const char *owner, const char *group,
                        int perm_owner, int perm_group, int perm_other);

/* Recursively free a node and its whole subtree. NULL-safe. */
void   tree_free(Node *root);

/* Attach `child` under `parent` (parent must be a dir, child detached,
 * no sibling with the same name). Children stay sorted by name (strcmp). */
FSError tree_attach(Node *parent, Node *child);

/* Unlink `child` from its parent; the node stays alive (used by move). */
FSError tree_detach(Node *child);

/* Lookups (read-only). All accept NULL root safely (return NULL). */
Node   *tree_find_by_id(Node *root, int id);
Node   *tree_find_child(Node *parent, const char *name);
Node   *tree_find_by_path(Node *root, const char *path);  /* "/a/b" */

/* Build the absolute path of `node` into `buf`. FS_ERR_NO_SPACE if too small. */
FSError tree_get_path(const Node *node, char *buf, size_t buf_size);

/* Stats. */
int     tree_count(const Node *root);       /* nodes in subtree, 0 if NULL */
int     tree_depth(const Node *root);       /* root alone = 0              */

/* Terminal debug dump (M1 proof-of-work; also used by tests). */
void    tree_print(const Node *root, int indent);

#endif /* FSPA_TREE_H */
