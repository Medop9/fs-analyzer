
/* ============================================================================
 * test_audit.c — M5 SECURITY AUDIT TESTS
 * ==========================================================================*/

#include "audit.h"
#include "tree.h"
#include <stdio.h>
#include <stdlib.h>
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

/* Find a finding using its path and rule ID. */
static const SecurityFinding *find_finding(
    const AuditReport *report,
    const char *path,
    const char *rule_id)
{
    int i;

    if (report == NULL || path == NULL || rule_id == NULL) {
        return NULL;
    }

    for (i = 0; i < report->count; i++) {
        if (strcmp(report->items[i].path, path) == 0 &&
            strcmp(report->items[i].rule_id, rule_id) == 0) {
            return &report->items[i];
        }
    }

    return NULL;
}

/* Check whether a file contains a specific text. */
static int file_contains(const char *filepath, const char *text)
{
    FILE *file;
    char buffer[8192];
    size_t n;

    file = fopen(filepath, "r");
    if (file == NULL) {
        return 0;
    }

    n = fread(buffer, 1, sizeof(buffer) - 1, file);
    buffer[n] = '\0';

    fclose(file);

    return strstr(buffer, text) != NULL;
}

/* Build the 12-node fixture defined in AUDIT_RULES.md. */
static Node *build_fixture(void)
{
    Node *root;
    Node *etc;
    Node *passwd;
    Node *shadow;
    Node *home;
    Node *alice;
    Node *id_rsa;
    Node *notes;
    Node *tmp;
    Node *shared;
    Node *opt;
    Node *tool;

    root = tree_create_node("/", NODE_DIR, "root", "root", 7, 5, 5);
    etc = tree_create_node("etc", NODE_DIR, "root", "root", 7, 5, 5);
    passwd = tree_create_node("passwd", NODE_FILE, "root", "root", 6, 4, 4);
    shadow = tree_create_node("shadow", NODE_FILE, "root", "root", 6, 0, 0);
    home = tree_create_node("home", NODE_DIR, "root", "root", 7, 5, 5);
    alice = tree_create_node("alice", NODE_DIR, "alice", "users", 7, 5, 0);
    id_rsa = tree_create_node("id_rsa", NODE_FILE, "alice", "users", 6, 4, 0);
    notes = tree_create_node("notes.txt", NODE_FILE, "alice", "users", 6, 4, 0);
    tmp = tree_create_node("tmp", NODE_DIR, "root", "root", 7, 7, 7);
    shared = tree_create_node("shared.txt", NODE_FILE, "root", "root", 6, 6, 6);
    opt = tree_create_node("opt", NODE_DIR, "root", "root", 6, 0, 0);
    tool = tree_create_node("tool.bin", NODE_FILE, "root", "root", 6, 4, 4);

    if (root == NULL || etc == NULL || passwd == NULL ||
        shadow == NULL || home == NULL || alice == NULL ||
        id_rsa == NULL || notes == NULL || tmp == NULL ||
        shared == NULL || opt == NULL || tool == NULL) {
        tree_free(root);
        tree_free(etc);
        tree_free(passwd);
        tree_free(shadow);
        tree_free(home);
        tree_free(alice);
        tree_free(id_rsa);
        tree_free(notes);
        tree_free(tmp);
        tree_free(shared);
        tree_free(opt);
        tree_free(tool);
        return NULL;
    }

    if (tree_attach(root, etc) != FS_OK ||
        tree_attach(etc, passwd) != FS_OK ||
        tree_attach(etc, shadow) != FS_OK ||
        tree_attach(root, home) != FS_OK ||
        tree_attach(home, alice) != FS_OK ||
        tree_attach(alice, id_rsa) != FS_OK ||
        tree_attach(alice, notes) != FS_OK ||
        tree_attach(root, tmp) != FS_OK ||
        tree_attach(tmp, shared) != FS_OK ||
        tree_attach(root, opt) != FS_OK ||
        tree_attach(opt, tool) != FS_OK) {
        tree_free(root);
        return NULL;
    }

    return root;
}

int main(void)
{
    Node *root;
    Node *opt;
    AuditReport *report;
    const SecurityFinding *finding;
    int original_count;
    int original_root_id;
    int original_opt_permissions;
    int export_ok;

    printf("=== M5 SECURITY AUDIT TESTS ===\n\n");

    root = build_fixture();

    /* 1. Fixture creation */
    CHECK(root != NULL);

    if (root == NULL) {
        return 1;
    }

    /* 2. Fixture contains exactly 12 nodes */
    CHECK(tree_count(root) == 12);

    original_count = tree_count(root);
    original_root_id = root->id;

    opt = root->children[2];
    original_opt_permissions = opt->perm_owner;

    /* 3. Audit execution */
    report = audit_run(root, "auditor", "users");
    CHECK(report != NULL);

    if (report == NULL) {
        tree_free(root);
        return 1;
    }

    /* 4-5. Total findings */
    CHECK(report->count == 6);

    CHECK(
        report->critical_count == 2 &&
        report->high_count == 2 &&
        report->medium_count == 1 &&
        report->low_count == 1 &&
        report->info_count == 0
    );

    /* 6-10. Expected findings */
    CHECK(find_finding(report, "/etc/passwd", "R5") != NULL);

    CHECK(find_finding(report, "/home/alice/id_rsa", "R5") != NULL);

    CHECK(find_finding(report, "/tmp", "R2") != NULL);

    CHECK(find_finding(report, "/tmp/shared.txt", "R1") != NULL);

    CHECK(find_finding(report, "/opt", "R3") != NULL);

    CHECK(find_finding(report, "/opt/tool.bin", "R4") != NULL);

    /* 11. R5 severity */
    finding = find_finding(report, "/etc/passwd", "R5");
    CHECK(finding != NULL && finding->severity == SEV_CRITICAL);

    /* 12. R1 severity */
    finding = find_finding(report, "/tmp/shared.txt", "R1");
    CHECK(finding != NULL && finding->severity == SEV_HIGH);

    /* 13. R3 severity */
    finding = find_finding(report, "/opt", "R3");
    CHECK(finding != NULL && finding->severity == SEV_MEDIUM);

    /* 14. R4 severity */
    finding = find_finding(report, "/opt/tool.bin", "R4");
    CHECK(finding != NULL && finding->severity == SEV_LOW);

    /* 15-17. Audit must not modify the tree */
    CHECK(tree_count(root) == original_count);

    CHECK(root->id == original_root_id);

    CHECK(opt->perm_owner == original_opt_permissions);

    /* 18. Audit user and group */
    CHECK(
        strcmp(report->audit_user, "auditor") == 0 &&
        strcmp(report->audit_group, "users") == 0
    );

    /* 19. Severity names */
    CHECK(strcmp(audit_severity_string(SEV_CRITICAL), "CRITICAL") == 0);

    CHECK(strcmp(audit_severity_string(SEV_HIGH), "HIGH") == 0);

    /* 20. Rule names */
    CHECK(audit_rule_name("R1") != NULL);

    CHECK(audit_rule_name("UNKNOWN") == NULL);

    /* 21. CSV export */
    export_ok = audit_export(report, "audit_test.csv");
    CHECK(export_ok == FS_OK);

    /* 22. CSV header */
    CHECK(
        file_contains(
            "audit_test.csv",
            "severity,rule_id,rule,node_id,path,effective,message"
        )
    );

    /* 23. CSV totals */
    CHECK(file_contains("audit_test.csv", "# totals: critical=2,high=2"));

    /* 24. Markdown export */
    export_ok = audit_export(report, "audit_test.md");
    CHECK(export_ok == FS_OK);

    /* 25. Markdown title */
    CHECK(file_contains("audit_test.md", "# FSPA Security Audit Report"));

    /* 26. Markdown findings */
    CHECK(file_contains("audit_test.md", "/etc/passwd"));

    /* 27. Unsupported extension */
    CHECK(audit_export(report, "audit_test.txt") == FS_ERR_INVALID);

    /* 28. Invalid report */
    CHECK(audit_export(NULL, "audit_test.csv") == FS_ERR_INVALID);

    /* 29. Invalid filepath */
    CHECK(audit_export(report, NULL) == FS_ERR_INVALID);

    /* Cleanup */
    audit_report_free(report);
    audit_report_free(NULL);

    remove("audit_test.csv");
    remove("audit_test.md");

    tree_free(root);

    printf("\n================================\n");
    printf("passed: %d   failed: %d\n", passed, failed);
    printf("================================\n");

    return failed == 0 ? 0 : 1;
}
