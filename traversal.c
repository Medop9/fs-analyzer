/* ============================================================================
 * traversal.c — M4 BFS / DFS  (OWNER: Member 4)
 * ----------------------------------------------------------------------------
 * STUB: visit_list lifecycle works; traversals are not implemented yet.
 * ==========================================================================*/
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

VisitList *visit_list_create(void)
{
    VisitList *list = calloc(1, sizeof *list);
    if (!list) return NULL;
    list->capacity = 16;
    list->items = calloc((size_t)list->capacity, sizeof *list->items);
    if (!list->items) { free(list); return NULL; }
    return list;
}

FSError visit_list_append(VisitList *list, const Node *node, int depth)
{
    if (!list || !node) return FS_ERR_INVALID;
    if (list->count == list->capacity) {
        int cap = list->capacity * 2;
        VisitEntry *grown = realloc(list->items, (size_t)cap * sizeof *grown);
        if (!grown) return FS_ERR_NO_SPACE;
        list->items = grown;
        list->capacity = cap;
    }
    list->items[list->count].node  = node;
    list->items[list->count].id    = node->id;
    list->items[list->count].depth = depth;
    list->count++;
    return FS_OK;
}

void visit_list_free(VisitList *list)
{
    if (!list) return;
    free(list->items);
    free(list);
}

FSError visit_list_format(const VisitList *list, char *buf, size_t buf_size)
{
    if (!list || !buf || buf_size == 0) return FS_ERR_INVALID;
    buf[0] = '\0';
    size_t used = 0;
    for (int i = 0; i < list->count; i++) {
        char path[FS_PATH_MAX];
        if (tree_get_path(list->items[i].node, path, sizeof path) != FS_OK)
            snprintf(path, sizeof path, "?");
        int n = snprintf(buf + used, buf_size - used, "%2d. %s (depth %d)\n",
                         i + 1, path, list->items[i].depth);
        if (n < 0 || (size_t)n >= buf_size - used) return FS_ERR_NO_SPACE;
        used += (size_t)n;
    }
    return FS_OK;
}

FSError traversal_bfs(const Node *root, VisitList *out)
{
    (void)root; (void)out;
    return FS_ERR_NOT_IMPLEMENTED;
}

FSError traversal_dfs_preorder(const Node *root, VisitList *out)
{
    (void)root; (void)out;
    return FS_ERR_NOT_IMPLEMENTED;
}

FSError traversal_dfs_postorder(const Node *root, VisitList *out)
{
    (void)root; (void)out;
    return FS_ERR_NOT_IMPLEMENTED;
}
