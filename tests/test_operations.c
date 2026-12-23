#include "common.h"
#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

#define CHECK(condition, description) do { \
    if (condition) { \
        passed++; \
        printf("[PASS] %s\n", description); \
    } else { \
        failed++; \
        printf("[FAIL] %s\n", description); \
    } \
} while (0)

int main(void)
{
    Node *root = tree_create_node("/", NODE_DIR,
                                  "root", "root", 7, 5, 5);
    Node *a = NULL;
    Node *sibling = NULL;
    Node *b = NULL;
    Node *child = NULL;
    Node *moving = NULL;
    int deleted = 0;

    CHECK(root != NULL, "Create root");

    if (!root)
        return 1;

    /* ADD */
    CHECK(ops_add(root, "A", NODE_DIR, "user", "users", &a) == FS_OK,
          "Add directory");

    CHECK(ops_add(a, "sibling", NODE_FILE, "user", "users",
                  &sibling) == FS_OK,
          "Add file inside directory");

    CHECK(ops_add(a, "B", NODE_DIR, "user", "users", &b) == FS_OK,
          "Add nested directory");

    CHECK(ops_add(b, "child", NODE_FILE, "user", "users",
                  &child) == FS_OK,
          "Add child file");

    CHECK(ops_add(a, "B", NODE_DIR, "user", "users", NULL)
          == FS_ERR_EXISTS, "Reject duplicate name");

    CHECK(ops_add(root, "bad/name", NODE_FILE, "user", "users", NULL)
          == FS_ERR_INVALID, "Reject slash in name");

    CHECK(ops_add(root, ".", NODE_FILE, "user", "users", NULL)
          == FS_ERR_INVALID, "Reject dot name");

    CHECK(ops_add(root, "..", NODE_FILE, "user", "users", NULL)
          == FS_ERR_INVALID, "Reject double-dot name");

    /* RENAME */
    CHECK(ops_rename(b, "sibling") == FS_ERR_EXISTS,
          "Reject rename collision");

    CHECK(ops_rename(b, "renamed") == FS_OK,
          "Rename directory successfully");

    CHECK(strcmp(b->name, "renamed") == 0,
          "Verify new name");

    CHECK(ops_rename(root, "newroot") == FS_ERR_INVALID,
          "Reject root rename");

    /* ROOT PROTECTION */
    CHECK(ops_delete(root, &deleted) == FS_ERR_INVALID,
          "Reject root deletion");

    CHECK(ops_move(root, a) == FS_ERR_INVALID,
          "Reject root move");

    /* MOVE */
    CHECK(ops_move(a, b) == FS_ERR_IS_DESCENDANT,
          "Reject moving directory into descendant");

    CHECK(ops_move(a, a) == FS_ERR_IS_DESCENDANT,
          "Reject moving directory into itself");

    CHECK(ops_add(root, "moving", NODE_FILE, "user", "users",
                  &moving) == FS_OK,
          "Create file to move");

    CHECK(ops_move(moving, b) == FS_OK,
          "Move file into another directory");

    CHECK(moving->parent == b,
          "Verify new parent after move");

    char path[FS_PATH_MAX];

    CHECK(tree_get_path(moving, path, sizeof path) == FS_OK &&
          strcmp(path, "/A/renamed/moving") == 0,
          "Verify path after move");

    /* DELETE */
    CHECK(ops_delete(b, &deleted) == FS_OK,
          "Delete directory and subtree");

    CHECK(deleted == 3 &&
          tree_find_child(a, "renamed") == NULL,
          "Verify deleted subtree count and removal");

    tree_free(root);

    printf("\n============================\n");
    printf("passed: %d failed: %d\n", passed, failed);
    printf("============================\n");

    return failed == 0 ? 0 : 1;
}
