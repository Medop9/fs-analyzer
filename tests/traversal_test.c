#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "traversal.h"
#include "queue.h"
#include "tree.h"

static int failures = 0;

#define CHECK(cond, msg)                                         \
    do {                                                         \
        if (cond) {                                              \
            printf("[PASS] %s\n", msg);                          \
        } else {                                                 \
            printf("[FAIL] %s  (line %d)\n", msg, __LINE__);     \
            failures++;                                          \
        }                                                        \
    } while (0)

/* ---------- Fixture ----------
 *   /
 *   +-- etc
 *   |    +-- passwd
 *   +-- home
 *        +-- alice
 *        |    +-- notes.txt
 *        +-- bob
 */
static Node *make_dir(const char *name) {
    return tree_create_node(name, NODE_DIR, "root", "root", 7, 5, 5);
}

static Node *make_file(const char *name) {
    return tree_create_node(name, NODE_FILE, "root", "root", 6, 4, 4);
}

static Node *build_fixture(void) {
    Node *root  = make_dir("/");
    Node *etc   = make_dir("etc");
    Node *home  = make_dir("home");
    Node *alice = make_dir("alice");
    Node *bob   = make_dir("bob");
    Node *passwd = make_file("passwd");
    Node *notes  = make_file("notes.txt");

    if (!root || !etc || !home || !alice || !bob || !passwd || !notes) {
        printf("Fixture creation failed\n");
        exit(1);
    }

    tree_attach(root, etc);
    tree_attach(root, home);
    tree_attach(etc, passwd);
    tree_attach(home, alice);
    tree_attach(home, bob);
    tree_attach(alice, notes);
    return root;
}

/* Compare a visit list with expected names and depths. */
static void check_list(const char *label, const VisitList *list,
                       const char *names[], const int depths[], int n) {
    int ok = (list != NULL && list->count == n);

    if (!ok) {
        printf("[FAIL] %s: wrong count (got %d, expected %d)\n",
               label, list ? list->count : -1, n);
        failures++;
        return;
    }
    for (int i = 0; i < n; i++) {
        const VisitEntry *e = &list->items[i];
        if (strcmp(e->node->name, names[i]) != 0 || e->depth != depths[i]) {
            printf("[FAIL] %s: position %d is %s (depth %d), expected %s (depth %d)\n",
                   label, i, e->node->name, e->depth, names[i], depths[i]);
            ok = 0;
        }
        if (e->id != e->node->id) {
            printf("[FAIL] %s: position %d has wrong id\n", label, i);
            ok = 0;
        }
    }
    if (ok)
        printf("[PASS] %s\n", label);
    else
        failures++;
}

/* ---------- Queue tests ---------- */
static void test_queue(Node *root) {
    printf("\n--- Queue ---\n");
    Queue q;
    QueueEntry e;

    CHECK(queue_init(&q) == FS_OK, "queue_init succeeds");
    CHECK(queue_is_empty(&q), "new queue is empty");
    CHECK(queue_size(&q) == 0, "new queue has size 0");
    CHECK(queue_pop(&q, &e) == FS_ERR_NOT_FOUND, "pop on empty queue gives FS_ERR_NOT_FOUND");

    CHECK(queue_push(&q, root, 1) == FS_OK, "push 1");
    CHECK(queue_push(&q, root, 2) == FS_OK, "push 2");
    CHECK(queue_push(&q, root, 3) == FS_OK, "push 3");
    CHECK(queue_size(&q) == 3, "size is 3 after 3 pushes");
    CHECK(!queue_is_empty(&q), "queue is not empty");

    CHECK(queue_pop(&q, &e) == FS_OK && e.depth == 1 && e.node == root, "FIFO: first pop gives 1");
    CHECK(queue_pop(&q, &e) == FS_OK && e.depth == 2, "FIFO: second pop gives 2");
    CHECK(queue_pop(&q, &e) == FS_OK && e.depth == 3, "FIFO: third pop gives 3");
    CHECK(queue_is_empty(&q), "queue is empty again");

    /* Growth: 100 entries is more than the starting capacity */
    int ok = 1;
    for (int i = 0; i < 100; i++)
        if (queue_push(&q, root, i) != FS_OK) ok = 0;
    CHECK(ok && queue_size(&q) == 100, "100 pushes work (queue grows)");
    ok = 1;
    for (int i = 0; i < 100; i++)
        if (queue_pop(&q, &e) != FS_OK || e.depth != i) ok = 0;
    CHECK(ok && queue_is_empty(&q), "100 pops come out in the same order");

    /* Wrap-around: move head/tail forward, then fill past the array end */
    for (int i = 0; i < 10; i++) queue_push(&q, root, i);
    for (int i = 0; i < 10; i++) queue_pop(&q, &e);
    ok = 1;
    for (int i = 0; i < 30; i++)
        if (queue_push(&q, root, i) != FS_OK) ok = 0;
    for (int i = 0; i < 30; i++)
        if (queue_pop(&q, &e) != FS_OK || e.depth != i) ok = 0;
    CHECK(ok, "FIFO order is kept after wrap-around");

    queue_free(&q);
    CHECK(q.data == NULL, "queue_free resets the data pointer");

    /* NULL arguments */
    CHECK(queue_init(NULL) == FS_ERR_INVALID, "queue_init(NULL) gives FS_ERR_INVALID");
    CHECK(queue_push(NULL, root, 0) == FS_ERR_INVALID, "queue_push(NULL queue) gives FS_ERR_INVALID");
    CHECK(queue_pop(NULL, &e) == FS_ERR_INVALID, "queue_pop(NULL queue) gives FS_ERR_INVALID");
    queue_init(&q);
    CHECK(queue_push(&q, NULL, 0) == FS_ERR_INVALID, "queue_push(NULL node) gives FS_ERR_INVALID");
    CHECK(queue_pop(&q, NULL) == FS_ERR_INVALID, "queue_pop(NULL out) gives FS_ERR_INVALID");
    queue_free(&q);
    queue_free(NULL);   /* must not crash */
}

/* ---------- Traversal tests ---------- */
static void test_traversals(Node *root) {
    printf("\n--- Traversals ---\n");

    const char *bfs_names[]  = {"/", "etc", "home", "passwd", "alice", "bob", "notes.txt"};
    const int   bfs_depths[] = {0, 1, 1, 2, 2, 2, 3};

    const char *pre_names[]  = {"/", "etc", "passwd", "home", "alice", "notes.txt", "bob"};
    const int   pre_depths[] = {0, 1, 2, 1, 2, 3, 2};

    const char *post_names[]  = {"passwd", "etc", "notes.txt", "alice", "bob", "home", "/"};
    const int   post_depths[] = {2, 1, 3, 2, 2, 1, 0};

    VisitList *list = visit_list_create();
    CHECK(list != NULL, "visit_list_create succeeds");
    CHECK(traversal_bfs(root, list) == FS_OK, "BFS returns FS_OK");
    check_list("BFS names and depths", list, bfs_names, bfs_depths, 7);
    visit_list_free(list);

    list = visit_list_create();
    CHECK(traversal_dfs_preorder(root, list) == FS_OK, "DFS preorder returns FS_OK");
    check_list("DFS preorder names and depths", list, pre_names, pre_depths, 7);
    visit_list_free(list);

    list = visit_list_create();
    CHECK(traversal_dfs_postorder(root, list) == FS_OK, "DFS postorder returns FS_OK");
    check_list("DFS postorder names and depths", list, post_names, post_depths, 7);
    visit_list_free(list);

    /* Root-only tree */
    Node *lonely = make_dir("/");
    list = visit_list_create();
    CHECK(traversal_bfs(lonely, list) == FS_OK && list->count == 1 && list->items[0].depth == 0,
          "BFS on a root-only tree visits 1 node");
    visit_list_free(list);
    tree_free(lonely);
}

/* ---------- Format tests ---------- */
static void test_format(Node *root) {
    printf("\n--- visit_list_format ---\n");

    VisitList *list = visit_list_create();
    traversal_bfs(root, list);

    char buf[1024];
    CHECK(visit_list_format(list, buf, sizeof(buf)) == FS_OK, "format with a big buffer returns FS_OK");

    Node *alice = tree_find_by_path(root, "/home/alice");
    char expected[128];
    snprintf(expected, sizeof(expected), "%d:/home/alice (2)\n", alice ? alice->id : -1);
    CHECK(alice != NULL && strstr(buf, expected) != NULL, "output contains '<id>:/home/alice (2)'");

    int newlines = 0;
    for (const char *p = buf; *p; p++)
        if (*p == '\n') newlines++;
    CHECK(newlines == 7, "output has 7 lines (one per node)");

    char small[5];
    memset(small, 'X', sizeof(small));
    CHECK(visit_list_format(list, small, sizeof(small)) == FS_ERR_NO_SPACE,
          "too-small buffer gives FS_ERR_NO_SPACE");
    CHECK(memchr(small, '\0', sizeof(small)) != NULL, "too-small buffer is still NUL-terminated");

    CHECK(visit_list_format(list, buf, 0) == FS_ERR_NO_SPACE, "buffer size 0 gives FS_ERR_NO_SPACE");
    CHECK(visit_list_format(NULL, buf, sizeof(buf)) == FS_ERR_INVALID, "format(NULL list) gives FS_ERR_INVALID");
    CHECK(visit_list_format(list, NULL, 10) == FS_ERR_INVALID, "format(NULL buffer) gives FS_ERR_INVALID");

    visit_list_free(list);
}

/* ---------- NULL argument tests ---------- */
static void test_null_args(Node *root) {
    printf("\n--- NULL arguments ---\n");
    VisitList *list = visit_list_create();

    CHECK(traversal_bfs(NULL, list) == FS_ERR_INVALID, "BFS(NULL root) gives FS_ERR_INVALID");
    CHECK(traversal_bfs(root, NULL) == FS_ERR_INVALID, "BFS(NULL list) gives FS_ERR_INVALID");
    CHECK(traversal_dfs_preorder(NULL, list) == FS_ERR_INVALID, "DFS preorder(NULL root) gives FS_ERR_INVALID");
    CHECK(traversal_dfs_preorder(root, NULL) == FS_ERR_INVALID, "DFS preorder(NULL list) gives FS_ERR_INVALID");
    CHECK(traversal_dfs_postorder(NULL, list) == FS_ERR_INVALID, "DFS postorder(NULL root) gives FS_ERR_INVALID");
    CHECK(traversal_dfs_postorder(root, NULL) == FS_ERR_INVALID, "DFS postorder(NULL list) gives FS_ERR_INVALID");
    CHECK(visit_list_append(NULL, root, 0) == FS_ERR_INVALID, "append(NULL list) gives FS_ERR_INVALID");
    CHECK(visit_list_append(list, NULL, 0) == FS_ERR_INVALID, "append(NULL node) gives FS_ERR_INVALID");
    CHECK(list->count == 0, "failed calls did not add anything");

    visit_list_free(list);
    visit_list_free(NULL);   /* must not crash */
}

int main(void) {
    Node *root = build_fixture();

    test_queue(root);
    test_traversals(root);
    test_format(root);
    test_null_args(root);

    tree_free(root);

    printf("\n%s (%d failure%s)\n",
           failures == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED",
           failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}