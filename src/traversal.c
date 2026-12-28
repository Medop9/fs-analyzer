#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "traversal.h"
#include "queue.h"
#include "tree.h"

#define VISIT_START_CAPACITY 16
#define PATH_BUF_SIZE        4096

VisitList *visit_list_create(void) {
    VisitList *list = malloc(sizeof(VisitList));
    if (list == NULL)
        return NULL;

    list->items = malloc(VISIT_START_CAPACITY * sizeof(VisitEntry));
    if (list->items == NULL) {
        free(list);
        return NULL;
    }

    list->count = 0;
    list->capacity = VISIT_START_CAPACITY;
    return list;
}

FSError visit_list_append(VisitList *list, const Node *node, int depth) {
    if (list == NULL || node == NULL || list->items == NULL)
        return FS_ERR_INVALID;

    if (list->count == list->capacity) {
        int new_capacity = list->capacity * 2;
        VisitEntry *bigger = realloc(list->items,
                                     (size_t)new_capacity * sizeof(VisitEntry));
        if (bigger == NULL)
            return FS_ERR_NO_SPACE;
        list->items = bigger;
        list->capacity = new_capacity;
    }

    list->items[list->count].node = node;
    list->items[list->count].id = node->id;
    list->items[list->count].depth = depth;
    list->count++;
    return FS_OK;
}

void visit_list_free(VisitList *list) {
    if (list == NULL)
        return;
    free(list->items);
    free(list);
}

FSError visit_list_format(const VisitList *list, char *buf, size_t buf_size) {
    if (list == NULL || buf == NULL)
        return FS_ERR_INVALID;
    if (buf_size == 0)
        return FS_ERR_NO_SPACE;

    buf[0] = '\0';
    size_t used = 0;

    for (int i = 0; i < list->count; i++) {
        char path[PATH_BUF_SIZE];
        FSError err = tree_get_path(list->items[i].node, path, sizeof(path));
        if (err != FS_OK)
            return err;

        char line[PATH_BUF_SIZE + 64];
        int len = snprintf(line, sizeof(line), "%d:%s (%d)\n",
                           list->items[i].id, path, list->items[i].depth);
        if (len < 0)
            return FS_ERR_INVALID;

        /* Need room for the line plus the final '\0' */
        if ((size_t)len >= buf_size - used)
            return FS_ERR_NO_SPACE;

        memcpy(buf + used, line, (size_t)len + 1);
        used += (size_t)len;
    }
    return FS_OK;
}

/* ---------- BFS (uses a FIFO queue) ---------- */

FSError traversal_bfs(const Node *root, VisitList *out) {
    if (root == NULL || out == NULL)
        return FS_ERR_INVALID;

    Queue q;
    FSError err = queue_init(&q);
    if (err != FS_OK)
        return err;

    err = queue_push(&q, root, 0);

    while (err == FS_OK && !queue_is_empty(&q)) {
        QueueEntry current;

        err = queue_pop(&q, &current);
        if (err != FS_OK)
            break;

        err = visit_list_append(out, current.node, current.depth);
        if (err != FS_OK)
            break;

        for (int i = 0; i < current.node->child_count; i++) {
            err = queue_push(&q, current.node->children[i], current.depth + 1);
            if (err != FS_OK)
                break;
        }
    }

    queue_free(&q);   /* one single exit: the queue is always freed */
    return err;
}

/* ---------- DFS (uses recursion, not an explicit stack) ---------- */

static FSError dfs_preorder_rec(const Node *node, int depth, VisitList *out) {
    FSError err = visit_list_append(out, node, depth);   /* node first */
    if (err != FS_OK)
        return err;

    for (int i = 0; i < node->child_count; i++) {
        err = dfs_preorder_rec(node->children[i], depth + 1, out);
        if (err != FS_OK)
            return err;
    }
    return FS_OK;
}

static FSError dfs_postorder_rec(const Node *node, int depth, VisitList *out) {
    for (int i = 0; i < node->child_count; i++) {
        FSError err = dfs_postorder_rec(node->children[i], depth + 1, out);
        if (err != FS_OK)
            return err;
    }
    return visit_list_append(out, node, depth);          /* node last */
}

FSError traversal_dfs_preorder(const Node *root, VisitList *out) {
    if (root == NULL || out == NULL)
        return FS_ERR_INVALID;
    return dfs_preorder_rec(root, 0, out);
}

FSError traversal_dfs_postorder(const Node *root, VisitList *out) {
    if (root == NULL || out == NULL)
        return FS_ERR_INVALID;
    return dfs_postorder_rec(root, 0, out);
}