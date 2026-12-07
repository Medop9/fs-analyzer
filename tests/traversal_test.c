#include <stdio.h>
#include <string.h>
#include "tree.h"
#include "traversal.h"

#define MAX_VISITED 64

static char visited_names[MAX_VISITED][MAX_NAME_LEN];
static int visited_count = 0;

/* Visit function: remember the name of each visited node */
static void record_visit(Node *node) {
    if (visited_count < MAX_VISITED)
        snprintf(visited_names[visited_count], MAX_NAME_LEN, "%s", node->name);
    visited_count++;
}

/* Compare what we visited with what we expect. Returns 1 if OK, 0 if not. */
static int check_order(const char *label, const char *expected[], int expected_count) {
    int ok = 1;

    if (visited_count != expected_count) {
        printf("[FAIL] %s: visited %d nodes, expected %d\n",
               label, visited_count, expected_count);
        ok = 0;
    } else {
        for (int i = 0; i < expected_count; i++) {
            if (strcmp(visited_names[i], expected[i]) != 0) {
                printf("[FAIL] %s: position %d is '%s', expected '%s'\n",
                       label, i, visited_names[i], expected[i]);
                ok = 0;
            }
        }
    }

    if (ok)
        printf("[PASS] %s\n", label);
    return ok;
}

int main(void) {
    int failures = 0;

    FileTree *tree = tree_create();
    if (tree == NULL) {
        printf("tree_create failed\n");
        return 1;
    }

    /* Build:  /  ->  A (C, D)   and   B (E, F) */
    Node *a = tree_create_node(tree, "A", NODE_DIR);
    Node *b = tree_create_node(tree, "B", NODE_DIR);
    Node *c = tree_create_node(tree, "C", NODE_FILE);
    Node *d = tree_create_node(tree, "D", NODE_FILE);
    Node *e = tree_create_node(tree, "E", NODE_FILE);
    Node *f = tree_create_node(tree, "F", NODE_FILE);

    tree_attach_child(tree->root, a);
    tree_attach_child(tree->root, b);
    tree_attach_child(a, c);
    tree_attach_child(a, d);
    tree_attach_child(b, e);
    tree_attach_child(b, f);

    const char *expected_bfs[] = {"/", "A", "B", "C", "D", "E", "F"};
    const char *expected_dfs[] = {"/", "A", "C", "D", "B", "E", "F"};

    /* Test BFS */
    visited_count = 0;
    StatusCode status = tree_bfs(tree, record_visit);
    if (status != STATUS_OK) {
        printf("[FAIL] BFS returned an error code\n");
        failures++;
    }
    if (!check_order("BFS order", expected_bfs, 7))
        failures++;

    /* Test DFS */
    visited_count = 0;
    status = tree_dfs(tree, record_visit);
    if (status != STATUS_OK) {
        printf("[FAIL] DFS returned an error code\n");
        failures++;
    }
    if (!check_order("DFS order", expected_dfs, 7))
        failures++;

    tree_destroy(tree);

    if (failures == 0)
        printf("All tests passed.\n");
    else
        printf("%d test(s) failed.\n", failures);

    return failures;
}