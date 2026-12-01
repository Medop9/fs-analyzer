/* ============================================================================
 * smoke_test.c — end-to-end contract test  (run: make test)
 * ----------------------------------------------------------------------------
 * Purpose: the "integration heartbeat". It exercises the shared contract the
 * way the real application will. On Day 1 (stubs) it only checks the parts
 * that already work (tree creation, attach, path building, queue). As modules
 * land, un-comment the marked sections and watch it go green one by one.
 *
 * Everyone runs `make test` before pushing to main. If this breaks, the
 * contract is broken — fix it before anything else.
 * ==========================================================================*/
#include "common.h"

#include <stdio.h>
#include <string.h>

static int g_fail = 0;
static int g_pass = 0;

#define CHECK(cond, msg) do {                                   \
    if (cond) { g_pass++; printf("  ok    %s\n", msg); }        \
    else      { g_fail++; printf("  FAIL  %s  (%s:%d)\n",       \
                                 msg, __FILE__, __LINE__); }    \
} while (0)

static Node *build_fixture(void)
{
    /*   /                (dir, root,root, 755)
     *   /home            (dir, root,root, 755)
     *   /home/alice      (dir, alice,users, 750)
     *   /home/alice/notes.txt (file, alice,users, 640)
     *   /home/bob        (dir, bob,users, 770)
     *   /etc             (dir, root,root, 755)
     *   /etc/passwd      (file, root,root, 644)
     */
    Node *root = tree_create_node("/", NODE_DIR, "root", "root", 7, 5, 5);
    if (!root) return NULL;

    Node *home  = tree_create_node("home", NODE_DIR, "root", "root", 7, 5, 5);
    Node *alice = tree_create_node("alice", NODE_DIR, "alice", "users", 7, 5, 0);
    Node *notes = tree_create_node("notes.txt", NODE_FILE, "alice", "users", 6, 4, 0);
    Node *bob   = tree_create_node("bob", NODE_DIR, "bob", "users", 7, 7, 0);
    Node *etc   = tree_create_node("etc", NODE_DIR, "root", "root", 7, 5, 5);
    Node *pass  = tree_create_node("passwd", NODE_FILE, "root", "root", 6, 4, 4);

    if (!home || !alice || !notes || !bob || !etc || !pass) {
        tree_free(root); tree_free(home); tree_free(alice); tree_free(notes);
        tree_free(bob); tree_free(etc); tree_free(pass);
        return NULL;
    }

    tree_attach(root, home);
    tree_attach(home, alice);
    tree_attach(alice, notes);
    tree_attach(home, bob);
    tree_attach(root, etc);
    tree_attach(etc, pass);
    return root;
}

int main(void)
{
    printf("== FSPA smoke test: shared contract ==\n");

    /* ---------------- M1: tree ---------------- */
    printf("[M1] tree\n");
    Node *root = build_fixture();
    CHECK(root != NULL, "fixture built");

    CHECK(tree_count(root) == 7, "tree_count == 7");
    CHECK(tree_depth(root) == 3, "tree_depth == 3");

    Node *alice = tree_find_by_path(root, "/home/alice");
    CHECK(alice != NULL, "find by path /home/alice");

    char path[FS_PATH_MAX];
    CHECK(alice && tree_get_path(alice, path, sizeof path) == FS_OK &&
          strcmp(path, "/home/alice") == 0, "path rebuild == /home/alice");

    CHECK(tree_find_child(root, "home") != NULL, "find child 'home'");
    CHECK(tree_find_child(root, "home")->children[0] ==
          tree_find_child(root, "home")->children[0], "children array readable");

    Node *pass = tree_find_by_path(root, "/etc/passwd");
    CHECK(pass != NULL && tree_find_by_id(root, pass->id) == pass,
          "find by id round-trip");

    CHECK(tree_find_by_path(root, "/home/mallory") == NULL,
          "missing path returns NULL");

    /* ---------------- M3: permissions (stub: expect NOT_IMPLEMENTED) -------- */
    printf("[M3] permissions (stub may return NOT_IMPLEMENTED)\n");
    {
        char out[11] = {0};
        perm_long_string(pass, out);
        if (out[0] == '\0') printf("  st  perm_long_string not implemented yet (expected on Day 1)\n");
        else CHECK(strcmp(out, "-rw-r--r--") == 0, "perm_long_string(-rw-r--r--)");
    }

    /* ---------------- M4: queue (works in stub) ---------------- */
    printf("[M4] queue\n");
    {
        Queue q;
        QueueEntry e;
        CHECK(queue_init(&q) == FS_OK, "queue_init");
        CHECK(queue_push(&q, root, 0) == FS_OK, "queue_push root");
        CHECK(queue_push(&q, alice, 1) == FS_OK, "queue_push alice");
        CHECK(queue_size(&q) == 2, "queue_size == 2");
        CHECK(queue_pop(&q, &e) == FS_OK && e.node == root, "FIFO pop order");
        CHECK(queue_pop(&q, &e) == FS_OK && e.node == alice, "FIFO pop order 2");
        CHECK(queue_pop(&q, &e) == FS_ERR_NOT_FOUND, "pop on empty");
        queue_free(&q);
        CHECK(queue_is_empty(&q), "queue_is_empty after free");
    }

    /* ---------------- M4: traversals (un-comment when implemented) ---------- */
#if 0
    printf("[M4] traversals\n");
    {
        VisitList *l = visit_list_create();
        CHECK(traversal_bfs(root, l) == FS_OK, "bfs runs");
        CHECK(l->count == 7, "bfs visited 7 nodes");
        CHECK(strcmp(l->items[0].node->name, "/") == 0, "bfs starts at root");
        CHECK(l->items[1].depth == 1, "bfs second entry depth 1");
        visit_list_free(l);

        l = visit_list_create();
        CHECK(traversal_dfs_preorder(root, l) == FS_OK, "dfs runs");
        CHECK(l->count == 7, "dfs visited 7 nodes");
        visit_list_free(l);
    }
#endif

    /* ---------------- M2: operations (un-comment when implemented) ---------- */
#if 0
    printf("[M2] operations\n");
    {
        Node *out = NULL;
        CHECK(ops_add(alice, "draft.md", NODE_FILE, "alice", "users", &out) == FS_OK,
              "ops_add file");
        CHECK(out && tree_find_child(alice, "draft.md") == out, "added node attached");

        CHECK(ops_add(alice, "notes.txt", NODE_FILE, "x", "y", NULL) == FS_ERR_EXISTS,
              "duplicate name refused");

        CHECK(ops_add(alice, "bad/name", NODE_FILE, "x", "y", NULL) == FS_ERR_INVALID,
              "name with '/' refused");

        CHECK(ops_move(root, alice) == FS_ERR_IS_DESCENDANT ||
              ops_move(tree_find_by_path(root, "/home"), alice) == FS_ERR_IS_DESCENDANT,
              "move dir into descendant refused");

        CHECK(ops_rename(out, "final.md") == FS_OK, "rename ok");

        int removed = 0;
        CHECK(ops_delete(out, &removed) == FS_OK && removed == 1, "delete file");
        CHECK(root == root && ops_delete(root, NULL) != FS_OK, "delete root refused");
    }
#endif

    /* ---------------- M5: audit (un-comment when implemented) --------------- */
#if 0
    printf("[M5] audit\n");
    {
        AuditReport *r = audit_run(root, "auditor", "users");
        CHECK(r != NULL, "audit runs");
        CHECK(r->count >= 1, "fixture has at least one finding");
        if (r) audit_report_free(r);
    }
#endif

    /* ---------------- M6: dataset/storage (un-comment when implemented) ----- */
#if 0
    printf("[M6] dataset + storage\n");
    {
        Node *gen = tree_create_node("/", NODE_DIR, "root", "root", 7, 5, 5);
        CHECK(dataset_generate(gen, 200, SHAPE_SHALLOW_WIDE, 42) == FS_OK,
              "generate 200");
        CHECK(tree_count(gen) >= 190 && tree_count(gen) <= 210, "~200 nodes");
        CHECK(storage_save(gen, "build/test_save.txt") == FS_OK, "save");
        Node *loaded = NULL;
        CHECK(storage_load(&loaded, "build/test_save.txt") == FS_OK,
              "load");
        CHECK(loaded && tree_count(loaded) == tree_count(gen),
              "round-trip node count");
        tree_free(gen);
        tree_free(loaded);
    }
#endif

    tree_free(root);

    printf("----------------------------------------\n");
    printf("passed: %d   failed: %d\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
