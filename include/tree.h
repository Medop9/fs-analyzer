#ifndef TREE_H
#define TREE_H

#include "common.h"

/* Tree lifecycle */
FileTree  *tree_create(void);
void       tree_destroy(FileTree *tree);

/* Node creation, linking & cleanup */
Node      *tree_create_node(FileTree *tree, const char *name, NodeType type);
StatusCode tree_attach_child(Node *parent, Node *child);
StatusCode tree_detach_child(Node *child);
void       tree_free_subtree(FileTree *tree, Node *node);

/* Lookups & path utilities */
Node      *tree_find_child(const Node *parent, const char *name);
Node      *tree_find_by_id(const FileTree *tree, int id);
Node      *tree_find_by_path(const FileTree *tree, const char *path);
StatusCode tree_get_path(const Node *node, char *out_buf, size_t buf_size);
bool       tree_is_descendant(const Node *ancestor, const Node *node);

/* Console visualization */
void       tree_print(const FileTree *tree);

#endif