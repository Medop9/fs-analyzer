#include "traversal.h"
#include "queue.h"

StatusCode tree_bfs(FileTree *tree, VisitFunction visit) {
    if (tree == NULL || visit == NULL)
        return ERR_NULL_ARG;

    if (tree->root == NULL)
        return STATUS_OK;

    Queue q;
    queue_init(&q);

    StatusCode status = queue_enqueue(&q, tree->root);
    if (status != STATUS_OK)
        return status;

    while (!queue_is_empty(&q)) {
        Node *current = NULL;

        status = queue_dequeue(&q, &current);
        if (status != STATUS_OK) {
            queue_clear(&q);
            return status;
        }

        visit(current);

        Node *child = current->first_child;
        while (child != NULL) {
            status = queue_enqueue(&q, child);
            if (status != STATUS_OK) {
                queue_clear(&q);
                return status;
            }
            child = child->next_sibling;
        }
    }

    queue_clear(&q);
    return STATUS_OK;
}
static void dfs_recursive(Node *node, VisitFunction visit) {
    while (node != NULL) {
        visit(node);

        if (node->first_child != NULL)
            dfs_recursive(node->first_child, visit);

        node = node->next_sibling;
    }
}

StatusCode tree_dfs(FileTree *tree, VisitFunction visit) {
    if (tree == NULL || visit == NULL)
        return ERR_NULL_ARG;

    if (tree->root == NULL)
        return STATUS_OK;

    dfs_recursive(tree->root, visit);
    return STATUS_OK;
}