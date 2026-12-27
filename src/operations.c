/*
 * operations.c — M2 FILE & DIRECTORY OPERATIONS
 * Owner: Member 2
 */

#include "operations.h"
#include "tree.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Validate a file or directory name. */
static int valid_name(const char *name)
{
    if (!name || name[0] == '\0')
        return 0;

    if (strlen(name) >= FS_NAME_MAX)
        return 0;

    if (strchr(name, '/') != NULL)
        return 0;

    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
        return 0;

    return 1;
}

/* Check whether node is ancestor of itself or another node. */
static int is_within(const Node *node, const Node *ancestor)
{
    for (const Node *p = node; p != NULL; p = p->parent) {
        if (p == ancestor)
            return 1;
    }

    return 0;
}

/* M2.1 — Add a file or directory. */
FSError ops_add(Node *parent, const char *name, NodeType type,
                const char *owner, const char *group, Node **out)
{
    if (out)
        *out = NULL;
    if (!parent || !name)
        return FS_ERR_INVALID;

    if (parent->type != NODE_DIR)
        return FS_ERR_NOT_DIR;

    if (!valid_name(name))
        return FS_ERR_INVALID;

    if (type != NODE_FILE && type != NODE_DIR)
        return FS_ERR_INVALID;

    if (tree_find_child(parent, name))
        return FS_ERR_EXISTS;

    /* Default permissions: 755. */
    Node *new_node = tree_create_node(
        name, type, owner, group, 7, 5, 5
    );

    if (!new_node)
        return FS_ERR_NO_SPACE;
    FSError result = tree_attach(parent, new_node);

    if (result != FS_OK) {
        tree_free(new_node);
        return result;
    }

    if (out)
        *out = new_node;

    return FS_OK;
}

/* M2.2 — Delete a node and its entire subtree. */
FSError ops_delete(Node *target, int *deleted_count)
{
    if (deleted_count)
        *deleted_count = 0;

    if (!target)
        return FS_ERR_INVALID;

    /* The root cannot be deleted. */
    if (!target->parent)
        return FS_ERR_INVALID;
    int count = tree_count(target);

    FSError result = tree_detach(target);

    if (result != FS_OK)
        return result;

    tree_free(target);

    if (deleted_count)
        *deleted_count = count;

    return FS_OK;
}

FSError ops_rename(Node *target, const char *new_name)
{
    if (!target || !new_name || !target->parent)
        return FS_ERR_INVALID;

    if (!valid_name(new_name))
        return FS_ERR_INVALID;

    Node *parent = target->parent;
    if (strcmp(target->name, new_name) == 0)
        return FS_OK;

    if (tree_find_child(parent, new_name))
        return FS_ERR_EXISTS;

    char *replacement = malloc(strlen(new_name) + 1);
    if (!replacement)
        return FS_ERR_NO_SPACE;

    strcpy(replacement, new_name);

    char *old_name = target->name;
    target->name = replacement;

    int index = 0;
    while (index < parent->child_count &&
           parent->children[index] != target)
        index++;
    if (index == parent->child_count) {
        target->name = old_name;
        free(replacement);
        return FS_ERR_NOT_FOUND;
    }

    while (index > 0 &&
           strcmp(parent->children[index - 1]->name,
                  target->name) > 0) {
        parent->children[index] = parent->children[index - 1];
        index--;
    }
    while (index + 1 < parent->child_count &&
           strcmp(parent->children[index + 1]->name,
                  target->name) < 0) {
        parent->children[index] = parent->children[index + 1];
        index++;
    }

    parent->children[index] = target;

    free(old_name);
    target->modified = time(NULL);
    parent->modified = time(NULL);

    return FS_OK;
}

FSError ops_move(Node *target, Node *new_parent)
{
    if (!target || !new_parent)
        return FS_ERR_INVALID;
    if (!target->parent)
        return FS_ERR_INVALID;

    if (new_parent->type != NODE_DIR)
        return FS_ERR_NOT_DIR;

    if (is_within(new_parent, target))
        return FS_ERR_IS_DESCENDANT;

    if (target->parent == new_parent)
        return FS_OK;

    if (tree_find_child(new_parent, target->name))
        return FS_ERR_EXISTS;

    Node *old_parent = target->parent;

    FSError result = tree_detach(target);
    if (result != FS_OK)
        return result;
    result = tree_attach(new_parent, target);

    if (result != FS_OK) {
        FSError rollback = tree_attach(old_parent, target);
        if (rollback != FS_OK)
            return rollback;
    }

    return result;
}

static Node *clone_subtree(const Node *src)
{
    if (!src)
        return NULL;

    Node *copy = tree_create_node(
        src->name, src->type, src->owner, src->group,
        src->perm_owner, src->perm_group, src->perm_other
    );

    if (!copy)
        return NULL;
    copy->size = src->size;
    copy->created = src->created;
    copy->modified = src->modified;

    for (int i = 0; i < src->child_count; i++) {
        Node *child_copy = clone_subtree(src->children[i]);

        if (!child_copy) {
            tree_free(copy);
            return NULL;
        }

        FSError result = tree_attach(copy, child_copy);
        if (result != FS_OK) {
            tree_free(child_copy);
            tree_free(copy);
            return NULL;
        }
    }
    return copy;
}

FSError ops_copy_subtree(const Node *src, Node *dst_parent, Node **out)
{
    if (out)
        *out = NULL;

    if (!src || !dst_parent)
        return FS_ERR_INVALID;

    if (dst_parent->type != NODE_DIR)
        return FS_ERR_NOT_DIR;

    if (!valid_name(src->name))
        return FS_ERR_INVALID;

    if (is_within(dst_parent, src))
        return FS_ERR_IS_DESCENDANT;

    if (tree_find_child(dst_parent, src->name))
        return FS_ERR_EXISTS;
    Node *copy = clone_subtree(src);
    if (!copy)
        return FS_ERR_NO_SPACE;

    FSError result = tree_attach(dst_parent, copy);

    if (result != FS_OK) {
        tree_free(copy);
        return result;
    }

    if (out)
        *out = copy;

    return FS_OK;
}