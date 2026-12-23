/* ============================================================================
 * tree.c — M1 TREE DATA STRUCTURE  (OWNER: Member 1)
 * ----------------------------------------------------------------------------
 * STARTER BASELINE — this file compiles and links from Day 1 so the whole team
 * can build the app against the contract immediately. Member 1 OWNS it: review
 * every line, extend the edge cases, and write tests/test_tree.c proving it.
 * It is intentionally minimal (no assertion hooks, no hash index, simple
 * sorted insert) — hardening it is part of the M1 deliverable.
 * ==========================================================================*/
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------------- */
const char *fs_error_string(FSError err)
{
    switch (err) {
    case FS_OK:                return "OK";
    case FS_ERR_INVALID:       return "invalid argument";
    case FS_ERR_EXISTS:        return "name already exists";
    case FS_ERR_NOT_FOUND:     return "not found";
    case FS_ERR_NO_SPACE:      return "no space / buffer too small";
    case FS_ERR_IS_DESCENDANT: return "cannot move a directory into itself or its descendant";
    case FS_ERR_NOT_DIR:       return "not a directory";
    case FS_ERR_IS_DIR:        return "is a directory";
    case FS_ERR_IO:            return "input/output error";
    case FS_ERR_NOT_IMPLEMENTED: return "not implemented";
    }
    return "unknown error";
}

/* ------------------------------------------------------------------------- */
static char *dup_str(const char *s)
{
    if (!s) return NULL;
    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (copy) memcpy(copy, s, len + 1);
    return copy;
}

static void copy_who(char dst[FS_WHO_MAX], const char *src)
{
    if (!src) { dst[0] = '\0'; return; }
    snprintf(dst, FS_WHO_MAX, "%s", src);
}

/* ------------------------------------------------------------------------- */
Node *tree_create_node(const char *name, NodeType type,
                       const char *owner, const char *group,
                       int perm_owner, int perm_group, int perm_other)
{
    if (!name || !*name) return NULL;
    if (perm_owner < 0 || perm_owner > 7 ||
        perm_group < 0 || perm_group > 7 ||
        perm_other < 0 || perm_other > 7) return NULL;

    Node *n = calloc(1, sizeof *n);
    if (!n) return NULL;

    n->name = dup_str(name);
    if (!n->name) { free(n); return NULL; }

    n->type         = type;
    n->parent       = NULL;
    n->children     = NULL;
    n->child_count  = 0;
    n->child_capacity = 0;
    n->perm_owner   = perm_owner;
    n->perm_group   = perm_group;
    n->perm_other   = perm_other;
    n->size         = 0;
    n->created      = n->modified = time(NULL);
    copy_who(n->owner, owner ? owner : "root");
    copy_who(n->group, group ? group : "root");

    /* Ids must be unique even for detached nodes (M2 creates, M6 selects by id),
       so a monotonic counter lives here. Ids are never reused. */
    {
        static int next_id = 1;
        n->id = next_id++;
    }
    return n;
}

/* ------------------------------------------------------------------------- */
void tree_free(Node *root)
{
    if (!root) return;
    for (int i = 0; i < root->child_count; i++)
        tree_free(root->children[i]);
    free(root->children);
    free(root->name);
    free(root);
}

/* ------------------------------------------------------------------------- */
FSError tree_attach(Node *parent, Node *child)
{
    if (!parent || !child) return FS_ERR_INVALID;
    if (parent->type != NODE_DIR) return FS_ERR_NOT_DIR;
    if (child->parent != NULL) return FS_ERR_INVALID; /* already attached   */
    if (child == parent) return FS_ERR_IS_DESCENDANT;
    if (tree_find_child(parent, child->name)) return FS_ERR_EXISTS;

    if (parent->child_count == parent->child_capacity) {
        int cap = parent->child_capacity ? parent->child_capacity * 2 : 4;
        Node **grown = realloc(parent->children, (size_t)cap * sizeof *grown);
        if (!grown) return FS_ERR_NO_SPACE;
        parent->children = grown;
        parent->child_capacity = cap;
    }

    /* sorted insert by name */
    int pos = parent->child_count;
    while (pos > 0 && strcmp(parent->children[pos - 1]->name, child->name) > 0)
        pos--;
    memmove(&parent->children[pos + 1], &parent->children[pos],
            (size_t)(parent->child_count - pos) * sizeof parent->children[0]);

    parent->children[pos] = child;
    parent->child_count++;
    child->parent = parent;
    parent->modified = time(NULL);
    return FS_OK;
}

/* ------------------------------------------------------------------------- */
FSError tree_detach(Node *child)
{
    if (!child || !child->parent) return FS_ERR_INVALID;
    Node *p = child->parent;
    for (int i = 0; i < p->child_count; i++) {
        if (p->children[i] == child) {
            memmove(&p->children[i], &p->children[i + 1],
                    (size_t)(p->child_count - i - 1) * sizeof p->children[0]);
            p->child_count--;
            child->parent = NULL;
            p->modified = time(NULL);
            return FS_OK;
        }
    }
    return FS_ERR_NOT_FOUND; /* corrupted parent link */
}

/* ------------------------------------------------------------------------- */
Node *tree_find_by_id(Node *root, int id)
{
    if (!root) return NULL;
    if (root->id == id) return root;
    for (int i = 0; i < root->child_count; i++) {
        Node *hit = tree_find_by_id(root->children[i], id);
        if (hit) return hit;
    }
    return NULL;
}

Node *tree_find_child(Node *parent, const char *name)
{
    if (!parent || !name || parent->type != NODE_DIR) return NULL;
    for (int i = 0; i < parent->child_count; i++)
        if (strcmp(parent->children[i]->name, name) == 0)
            return parent->children[i];
    return NULL;
}

Node *tree_find_by_path(Node *root, const char *path)
{
    if (!root || !path || path[0] != '/') return NULL;

    Node *cur = root;
    const char *p = path;
    while (*p == '/') p++;

    char seg[FS_NAME_MAX];
    while (*p) {
        size_t i = 0;
        while (p[i] && p[i] != '/') i++;
        if (i == 0 || i >= sizeof seg) return NULL;
        memcpy(seg, p, i);
        seg[i] = '\0';
        cur = tree_find_child(cur, seg);
        if (!cur) return NULL;
        p += i;
        while (*p == '/') p++;
    }
    return cur;
}

/* ------------------------------------------------------------------------- */
FSError tree_get_path(const Node *node, char *buf, size_t buf_size)
{
    if (!node || !buf || buf_size == 0) return FS_ERR_INVALID;
    if (!node->parent) {                   /* root */
        if (buf_size < 2) return FS_ERR_NO_SPACE;
        buf[0] = '/';
        buf[1] = '\0';
        return FS_OK;
    }

    size_t need = 0;                       /* one "/name" per component */
    for (const Node *n = node; n->parent; n = n->parent)
        need += strlen(n->name) + 1;
    if (need + 1 > buf_size) return FS_ERR_NO_SPACE;

    size_t pos = need;                     /* index of the NUL */
    buf[pos] = '\0';
    for (const Node *n = node; n->parent; n = n->parent) {
        size_t len = strlen(n->name);
        pos -= len;
        memcpy(buf + pos, n->name, len);
        pos -= 1;
        buf[pos] = '/';
    }
    return FS_OK;
}

/* ------------------------------------------------------------------------- */
int tree_count(const Node *root)
{
    if (!root) return 0;
    int total = 1;
    for (int i = 0; i < root->child_count; i++)
        total += tree_count(root->children[i]);
    return total;
}

int tree_depth(const Node *root)
{
    if (!root) return -1;                  /* empty tree                 */
    int deepest = -1;                      /* leaf: no children          */
    for (int i = 0; i < root->child_count; i++) {
        int d = tree_depth(root->children[i]);
        if (d > deepest) deepest = d;
    }
    return deepest + 1;                    /* root alone = 0 edges       */
}

/* ------------------------------------------------------------------------- */
void tree_print(const Node *root, int indent)
{
    if (!root) return;
    for (int i = 0; i < indent; i++) fputs("  ", stdout);
    printf("%s %s [id=%d owner=%s:%s perms=%d%d%d]\n",
           root->type == NODE_DIR ? "d" : "-",
           root->name, root->id,
           root->owner, root->group,
           root->perm_owner, root->perm_group, root->perm_other);
    for (int i = 0; i < root->child_count; i++)
        tree_print(root->children[i], indent + 1);
}
