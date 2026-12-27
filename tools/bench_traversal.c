#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "tree.h"
#include "traversal.h"

#define REPS      2000   /* one run is too fast to measure */
#define WIDE_DIRS 10

typedef FSError (*TraversalFn)(const Node *, VisitList *);

static Node *new_node(const char *name, NodeType type) {
    Node *n = tree_create_node(name, type, "root", "root", 7, 5, 5);
    if (n == NULL) {
        printf("Node creation failed\n");
        exit(1);
    }
    return n;
}

/* Shallow/wide: root -> 10 directories -> all the files. */
static Node *build_wide(int total) {
    Node *root = new_node("/", NODE_DIR);
    Node *dirs[WIDE_DIRS];
    char name[32];

    for (int i = 0; i < WIDE_DIRS; i++) {
        snprintf(name, sizeof(name), "dir%02d", i);
        dirs[i] = new_node(name, NODE_DIR);
        tree_attach(root, dirs[i]);
    }
    for (int i = 0; i < total - 1 - WIDE_DIRS; i++) {
        snprintf(name, sizeof(name), "file%05d", i);
        tree_attach(dirs[i % WIDE_DIRS], new_node(name, NODE_FILE));
    }
    return root;
}

/* Deep/narrow: a long chain, each level has one directory and one file. */
static Node *build_deep(int total) {
    Node *root = new_node("/", NODE_DIR);
    Node *current = root;
    int made = 1;

    while (made < total) {
        Node *dir = new_node("d", NODE_DIR);
        tree_attach(current, dir);
        made++;
        if (made < total) {
            tree_attach(current, new_node("f", NODE_FILE));
            made++;
        }
        current = dir;
    }
    return root;
}

/* Average time of one traversal, in microseconds. */
static double time_traversal(TraversalFn fn, const Node *root, int expected) {
    clock_t start = clock();

    for (int r = 0; r < REPS; r++) {
        VisitList *list = visit_list_create();
        if (list == NULL || fn(root, list) != FS_OK || list->count != expected) {
            printf("Traversal failed (expected %d nodes)\n", expected);
            exit(1);
        }
        visit_list_free(list);
    }

    clock_t end = clock();
    return (double)(end - start) * 1e6 / CLOCKS_PER_SEC / REPS;
}

static void run(const char *shape, Node *root, int size) {
    double bfs = time_traversal(traversal_bfs, root, size);
    double dfs = time_traversal(traversal_dfs_preorder, root, size);
    printf("| %-12s | %5d | %8.1f | %17.1f |\n", shape, size, bfs, dfs);
    tree_free(root);
}

int main(void) {
    const int sizes[] = {200, 1000, 5000};

    printf("| Shape        | Nodes | BFS (us) | DFS preorder (us) |\n");
    printf("|--------------|-------|----------|-------------------|\n");
    for (int i = 0; i < 3; i++)
        run("shallow/wide", build_wide(sizes[i]), sizes[i]);
    for (int i = 0; i < 3; i++)
        run("deep/narrow", build_deep(sizes[i]), sizes[i]);
    return 0;
}