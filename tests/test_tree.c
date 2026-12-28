#include "tree.h"
#include <stdio.h>
#include <string.h>

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond, msg)                                                 \
    do {                                                                 \
        if (cond) {                                                      \
            printf("[PASS] %s\n", (msg));                                \
            g_passed++;                                                  \
        } else {                                                         \
            printf("[FAIL] %s (line %d)\n", (msg), __LINE__);            \
            g_failed++;                                                  \
        }                                                                \
    } while (0)

int main(void) {
    /* 1. Create root and check initial count & depth */
    Node *root = tree_create_node("/", NODE_DIR, "root", "root", 7, 5, 5);
    CHECK(root != NULL, "create root directory");
    if (!root) {
        printf("passed: %d failed: %d\n", g_passed, g_failed);
        return 1;
    }
    CHECK(tree_count(root) == 1, "tree_count(root alone) == 1");
    CHECK(tree_depth(root) == 0, "tree_depth(root alone) == 0");

    /* 2. Create children and attach them: /a/b/c and /notes.txt */
    Node *a     = tree_create_node("a", NODE_DIR, "alice", "dev", 7, 5, 5);
    Node *b     = tree_create_node("b", NODE_DIR, "alice", "dev", 7, 5, 5);
    Node *c     = tree_create_node("c", NODE_FILE, "alice", "dev", 6, 4, 4);
    Node *notes = tree_create_node("notes.txt", NODE_FILE, "bob", "staff", 6, 4, 4);

    CHECK(a != NULL && b != NULL && c != NULL && notes != NULL,
          "create child nodes");
    CHECK(a->id != b->id && b->id != c->id && a->id != notes->id,
          "node IDs are unique");

    CHECK(tree_attach(root, a) == FS_OK, "attach /a");
    CHECK(tree_attach(root, notes) == FS_OK, "attach /notes.txt");
    CHECK(tree_attach(a, b) == FS_OK, "attach /a/b");
    CHECK(tree_attach(b, c) == FS_OK, "attach /a/b/c");

    CHECK(tree_count(root) == 5, "tree_count after attaching 4 children == 5");
    CHECK(tree_depth(root) == 3, "tree_depth of /a/b/c == 3");

    /* 3. Duplicate name, attach to file, already-attached child */
    Node *dup = tree_create_node("a", NODE_DIR, "root", "root", 7, 5, 5);
    CHECK(dup != NULL && tree_attach(root, dup) == FS_ERR_EXISTS,
          "duplicate name returns FS_ERR_EXISTS");
    tree_free(dup);

    Node *bad_child = tree_create_node("x.txt", NODE_FILE, "root", "root", 6, 4, 4);
    CHECK(bad_child != NULL && tree_attach(notes, bad_child) == FS_ERR_NOT_DIR,
          "attach to a file returns FS_ERR_NOT_DIR");
    tree_free(bad_child);

    CHECK(tree_attach(root, b) == FS_ERR_INVALID,
          "already-attached child returns FS_ERR_INVALID");

    /* 4. tree_find_child */
    CHECK(tree_find_child(root, "a") == a, "tree_find_child finds /a");
    CHECK(tree_find_child(root, "notes.txt") == notes, "tree_find_child finds /notes.txt");
    CHECK(tree_find_child(root, "does_not_exist") == NULL,
          "tree_find_child missing returns NULL");

    /* 5. tree_find_by_path & tree_find_by_id round-trip */
    CHECK(tree_find_by_path(root, "/") == root, "tree_find_by_path('/') == root");
    CHECK(tree_find_by_path(root, "/a/b") == b, "tree_find_by_path('/a/b') == b");
    CHECK(tree_find_by_path(root, "/a/b/c") == c, "tree_find_by_path('/a/b/c') == c");
    CHECK(tree_find_by_path(root, "/a/missing") == NULL,
          "tree_find_by_path missing returns NULL");

    CHECK(tree_find_by_id(root, b->id) == b, "tree_find_by_id round-trip for b");
    CHECK(tree_find_by_id(root, c->id) == c, "tree_find_by_id round-trip for c");
    CHECK(tree_find_by_id(root, -999) == NULL, "tree_find_by_id missing returns NULL");

    /* 6. tree_get_path (normal and too-small buffer) */
    char path_buf[FS_PATH_MAX];
    CHECK(tree_get_path(root, path_buf, sizeof(path_buf)) == FS_OK &&
              strcmp(path_buf, "/") == 0,
          "tree_get_path(root) == '/'");
    CHECK(tree_get_path(c, path_buf, sizeof(path_buf)) == FS_OK &&
              strcmp(path_buf, "/a/b/c") == 0,
          "tree_get_path(c) == '/a/b/c'");

    char tiny_buf[4];
    CHECK(tree_get_path(c, tiny_buf, sizeof(tiny_buf)) == FS_ERR_NO_SPACE,
          "tree_get_path too-small buffer returns FS_ERR_NO_SPACE");

    /* 7. tree_detach (child succeeds, root fails) */
    CHECK(tree_detach(root) != FS_OK, "tree_detach(root) returns error");
    CHECK(tree_detach(notes) == FS_OK, "tree_detach(notes) succeeds");
    CHECK(notes->parent == NULL, "detached node has NULL parent");
    CHECK(tree_find_child(root, "notes.txt") == NULL,
          "detached node no longer found under parent");
    CHECK(tree_count(root) == 4, "tree_count decrements after detach");
    tree_free(notes);

    /* 8. NULL safety & clean tree_free */
    CHECK(tree_count(NULL) == 0, "tree_count(NULL) == 0");
    CHECK(tree_find_by_id(NULL, 1) == NULL, "tree_find_by_id(NULL) == NULL");
    CHECK(tree_find_by_path(NULL, "/") == NULL, "tree_find_by_path(NULL) == NULL");
    CHECK(fs_error_string(FS_OK) != NULL, "fs_error_string returns non-NULL");

    tree_free(NULL);
    tree_free(root);

    printf("passed: %d failed: %d\n", g_passed, g_failed);
    return g_failed > 0 ? 1 : 0;
}