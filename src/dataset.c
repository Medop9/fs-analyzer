/* ============================================================================
 * dataset.c — M6 DATASET GENERATION  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Deterministic (seeded) generators for the three DatasetShape kinds:
 *   SHAPE_SHALLOW_WIDE : fan-out many children under a few directories
 *   SHAPE_DEEP_NARROW  : chain with one subdirectory and 3 files per level
 *   SHAPE_RANDOM       : mixture, random existing directory chosen per node
 * Name clashes are resolved by attach_unique() with a numeric suffix.
 * ==========================================================================*/
#include "dataset.h"
#include "tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* M6 helper: malloc + copy a string; used by attach_unique() when trying numbered name variants. */
/* Returns: malloc'd copy of s, or NULL if allocation fails. M6 helper used by attach_unique(). */
static char *dup_name(const char *s)
{
    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (copy) memcpy(copy, s, len + 1);
    return copy;
}

static const char *DIR_NAMES[] = { "home", "etc", "var", "usr", "tmp",
                                   "opt", "srv", "media" };
static const char *USER_NAMES[] = { "alice", "bob", "carol", "dave", "eve" };
static const char *FILE_NAMES[] = { "notes.txt", "report.pdf", "id_rsa",
                                    "data.csv", "image.png", "passwd",
                                    "makefile", "app.log" };

/* Attach a node under parent; on a name clash, try numbered variants.
 * Consumes (frees) the node if it cannot be attached. */
/* M6 helper: attach node to parent using M1 tree_attach(); on FS_ERR_EXISTS tries name_salt+k copies; frees node with M1 tree_free() if it cannot attach. */
/* Returns: 1 if attached (uses tree_attach from Member 1 tree.c; retries suffixed names on FS_ERR_EXISTS), 0 if it fails and frees node via Member 1 tree_free(). */
static int attach_unique(Node *parent, Node *node, int salt)
{
    FSError err = tree_attach(parent, node);
    if (err == FS_OK) return 1;
    if (err != FS_ERR_EXISTS) {
        tree_free(node);
        return 0;
    }

    char alt[FS_NAME_MAX];
    for (int k = 1; k < 50; k++) {
        snprintf(alt, sizeof alt, "%s_%d", node->name, salt + k);
        char *copy = dup_name(alt);
        if (!copy) {
            tree_free(node);
            return 0;
        }
        free(node->name);
        node->name = copy;

        err = tree_attach(parent, node);
        if (err == FS_OK) return 1;
        if (err != FS_ERR_EXISTS) break;
    }
    tree_free(node);
    return 0;
}

/* Public M6 dataset API (declared in dataset.h): fill empty root with node_count nodes in SHALLOW_WIDE / DEEP_NARROW / RANDOM shape; calls M1 tree_create_node(), tree_attach(), tree_free() and C rand(). Called by dataset_new_tree() and smoke_test. */
/* Returns: FS_OK on success, FS_ERR_INVALID for bad args, FS_ERR_NO_SPACE if allocation fails. M6 function; creates/attaches nodes with Member 1 tree_create_node() and tree_attach(). */
FSError dataset_generate(Node *root, int node_count, DatasetShape shape,
                         unsigned seed)
{
    if (!root || root->type != NODE_DIR || node_count < 1)
        return FS_ERR_INVALID;
    if (shape != SHAPE_SHALLOW_WIDE &&
        shape != SHAPE_DEEP_NARROW &&
        shape != SHAPE_RANDOM)
        return FS_ERR_INVALID;

    srand(seed);

    if (shape == SHAPE_SHALLOW_WIDE) {
        /* fan-out: ~50 children directly under root, the rest one level deep */
        int made = 1;
        for (int i = 0; made < node_count && i < 50; i++) {
            char name[32];
            snprintf(name, sizeof name, "dir_%02d", i);
            Node *d = tree_create_node(name, NODE_DIR, "root", "root", 7, 5, 5);
            if (!d || !attach_unique(root, d, i)) continue;
            made++;
            for (int j = 0; j < 100 && made < node_count; j++) {
                char fname[48];
                snprintf(fname, sizeof fname, "file_%02d_%03d.dat", i, j);
                Node *f = tree_create_node(fname, NODE_FILE, "root", "root",
                                           6, 4, 4);
                if (!f) continue;
                f->size = (size_t)(rand() % 100000);
                tree_attach(d, f);
                made++;
            }
        }
    } else if (shape == SHAPE_DEEP_NARROW) {
        /* chain: each directory holds 3 files and exactly one subdirectory */
        Node *cur = root;
        int made = 1;
        while (made < node_count) {
            char name[32];
            snprintf(name, sizeof name, "level_%04d", made);
            Node *d = tree_create_node(name, NODE_DIR, "root", "root", 7, 5, 0);
            if (!d || !attach_unique(cur, d, made)) break;
            made++;
            for (int j = 0; j < 3 && made < node_count; j++) {
                char fname[48];
                snprintf(fname, sizeof fname, "f_%04d_%d.txt", made, j);
                Node *f = tree_create_node(fname, NODE_FILE, "root", "root",
                                           6, 4, 0);
                if (!f) continue;
                tree_attach(d, f);
                made++;
            }
            cur = d;
        }
    } else if (shape == SHAPE_RANDOM) {
        /* Pick a random existing directory for each new node.
         * Uses a growable dir list (NOT a stack) so the walk cannot die early
         * when the first few children happen to be files. */
        Node **dirs = malloc((size_t)node_count * sizeof *dirs);
        if (!dirs) return FS_ERR_NO_SPACE;
        int dcount = 0;
        dirs[dcount++] = root;

        int made = 1;
        while (made < node_count && dcount > 0) {
            Node *parent = dirs[rand() % dcount];
            char name[64];
            const char *who = USER_NAMES[rand() % 5];
            if (rand() % 3 == 0) {          /* directory */
                snprintf(name, sizeof name, "%s_%05d",
                         DIR_NAMES[rand() % 8], made);
                Node *d = tree_create_node(name, NODE_DIR, who, "users",
                                           7, 5, (rand() % 4 == 0) ? 2 : 0);
                if (d && attach_unique(parent, d, made))
                    dirs[dcount++] = d;
            } else {                        /* file */
                snprintf(name, sizeof name, "%s_%05d",
                         FILE_NAMES[rand() % 8], made);
                Node *f = tree_create_node(name, NODE_FILE, who, "users",
                                           (rand() % 5 == 0) ? 6 : 4,
                                           (rand() % 5 == 0) ? 6 : 4,
                                           (rand() % 7 == 0) ? 6 : 0);
                if (f) {
                    f->size = (size_t)(rand() % 100000);
                    attach_unique(parent, f, made);
                }
            }
            made++;
            if (dcount >= node_count) break;
        }
        free(dirs);
    }
    return FS_OK;
}

/* Convenience: build a brand-new tree of `n` nodes. gui.c uses this for the
 * Generate buttons so no pointer juggling lives in the GUI file. */
/* Public M6 dataset API (declared in dataset.h): create fresh "/" Node via M1 tree_create_node(), fill it with dataset_generate(), free it via M1 tree_free() on failure; caller owns result. Called by GUI startup/Generate and smoke_test. */
/* Returns: new root Node* with generated tree, or NULL on failure. M6 function; uses Member 1 tree_create_node()/tree_free(). */
Node *dataset_new_tree(int n, DatasetShape shape, unsigned seed)
{
    Node *root = tree_create_node("/", NODE_DIR, "root", "root", 7, 5, 5);
    if (!root) return NULL;
    if (dataset_generate(root, n, shape, seed) != FS_OK) {
        tree_free(root);
        return NULL;
    }
    return root;
}
