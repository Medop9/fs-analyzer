
/* ============================================================================
 * test_permissions.c — M3 PERMISSION MANAGEMENT TESTS
 * ==========================================================================*/

#include "permissions.h"
#include "tree.h"
#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;
static int total = 0;

#define CHECK(expr) do {                                      \
    total++;                                                   \
    if (expr) {                                                \
        passed++;                                              \
        printf("ok %02d - %s\n", total, #expr);                \
    } else {                                                   \
        failed++;                                              \
        printf("FAIL %02d - %s\n", total, #expr);              \
    }                                                          \
} while (0)

int main(void)
{
    int owner = -1, group = -1, other = -1;

    char out4[4];
    char out10[10];
    char out11[11];
    char out5[5];

    Node *file = tree_create_node(
        "report.txt", NODE_FILE, "alice", "staff", 6, 4, 0
    );

    Node *dir = tree_create_node(
        "docs", NODE_DIR, "alice", "staff", 7, 5, 0
    );

    printf("=== M3 PERMISSIONS TESTS ===\n\n");

    /* 1. Node creation */
    CHECK(file != NULL && dir != NULL);

    if (file == NULL || dir == NULL) {
        tree_free(file);
        tree_free(dir);
        return 1;
    }

    /* 2-4. Valid octal parsing */
    CHECK(
        perm_parse_octal("755", &owner, &group, &other) == FS_OK &&
        owner == 7 && group == 5 && other == 5
    );

    CHECK(
        perm_parse_octal("0755", &owner, &group, &other) == FS_OK &&
        owner == 7 && group == 5 && other == 5
    );

    CHECK(
        perm_parse_octal("644", &owner, &group, &other) == FS_OK &&
        owner == 6 && group == 4 && other == 4
    );

    /* 5-7. Invalid octal parsing */
    CHECK(perm_parse_octal("789", &owner, &group, &other) == FS_ERR_INVALID);

    CHECK(
        perm_parse_octal("75", &owner, &group, &other) == FS_ERR_INVALID &&
        perm_parse_octal("7x5", &owner, &group, &other) == FS_ERR_INVALID &&
        perm_parse_octal(NULL, &owner, &group, &other) == FS_ERR_INVALID
    );

    /* 8. NULL output parameter is allowed */
    CHECK(
        perm_parse_octal("640", NULL, &group, &other) == FS_OK &&
        group == 4 && other == 0
    );

    /* 9-11. Format individual permission bits */
    perm_format(5, out4);
    CHECK(strcmp(out4, "r-x") == 0);

    perm_format(7, out4);
    CHECK(strcmp(out4, "rwx") == 0);

    perm_format(0, out4);
    CHECK(strcmp(out4, "---") == 0);

    /* 12. Format all node permissions */
    perm_format_node(file, out10);
    CHECK(strcmp(out10, "rw-r-----") == 0);
    
    /* 12. NULL node handling */
    perm_format_node(NULL, out10);
    CHECK(out10[0] == '\0');

    /* 13-14. Linux long format */
    perm_long_string(file, out11);
    CHECK(strcmp(out11, "-rw-r-----") == 0);

    perm_long_string(dir, out11);
    CHECK(strcmp(out11, "drwxr-x---") == 0);

    /* 15. Octal string */
    perm_octal_string(file, out5);
    CHECK(strcmp(out5, "640") == 0);

    /* 16-18. Effective permissions */
    CHECK(perm_effective(file, "alice", "staff") == 6);

    CHECK(perm_effective(file, "bob", "staff") == 4);

    CHECK(perm_effective(file, "bob", "other") == 0);

    /* 19. Permission checking */
    CHECK(
        perm_check(file, "alice", "staff", PERM_READ | PERM_WRITE) == 1 &&
        perm_check(file, "alice", "staff", PERM_EXEC) == 0 &&
        perm_check(file, "alice", "staff", 8) == 0 &&
        perm_check(NULL, "alice", "staff", PERM_READ) == 0
    );

    /* 20. Set and toggle permissions */
    CHECK(
        perm_set_bits(file, WHO_OWNER, 5) == FS_OK &&
        file->perm_owner == 5 &&
        perm_set_bits(file, WHO_OWNER, 8) == FS_ERR_INVALID &&
        file->perm_owner == 5 &&
        perm_set_bits(NULL, WHO_OWNER, 4) == FS_ERR_INVALID &&
        perm_set_bits(file, (PermWho)99, 4) == FS_ERR_INVALID &&
        perm_toggle_bit(file, WHO_OWNER, PERM_WRITE) == FS_OK &&
        file->perm_owner == 7 &&
        perm_toggle_bit(file, WHO_OWNER, 3) == FS_ERR_INVALID &&
        file->perm_owner == 7 &&
        perm_toggle_bit(NULL, WHO_OWNER, PERM_READ) == FS_ERR_INVALID &&
        perm_toggle_bit(file, (PermWho)99, PERM_READ) == FS_ERR_INVALID
    );

    /* Cleanup */
    tree_free(file);
    tree_free(dir);

    printf("\n================================\n");
    printf("passed: %d   failed: %d\n", passed, failed);
    printf("================================\n");

    return failed == 0 && passed == 20 ? 0 : 1;
}
