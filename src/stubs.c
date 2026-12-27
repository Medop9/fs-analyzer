/* ============================================================================
 * temp_stubs.c — TEMPORARY stub implementations (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Compiled ONLY while `GUI_STUBS=1` so the GUI can be built and tested before
 * the real modules land (the "never blocked" strategy). Delete this file from
 * the build the moment a module goes real: flip GUI_STUBS=0 in the Makefile
 * and fix whatever stops linking — that list IS your integration checklist.
 *
 * Rules:
 *   - Same signatures as the module headers, no exceptions.
 *   - Behaviour good enough that every button does something visible.
 * ==========================================================================*/
#include "common.h"
#include "tree.h"
#include "operations.h"
#include "permissions.h"
#include "queue.h"
#include "traversal.h"
#include "audit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup_name(const char *s)
{
    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (copy) memcpy(copy, s, len + 1);
    return copy;
}

/* ------------------------------- M2 stubs --------------------------------- */
FSError ops_add(Node *parent, const char *name, NodeType type,
                const char *owner, const char *group, Node **out)
{
    if (!parent || !name || !*name) return FS_ERR_INVALID;
    if (parent->type != NODE_DIR) return FS_ERR_NOT_DIR;
    if (tree_find_child(parent, name)) return FS_ERR_EXISTS;
    Node *n = tree_create_node(name, type, owner, group,
                               type == NODE_DIR ? 7 : 6,
                               type == NODE_DIR ? 5 : 4, 0);
    if (!n) return FS_ERR_NO_SPACE;
    FSError err = tree_attach(parent, n);
    if (err != FS_OK) { tree_free(n); return err; }
    if (out) *out = n;
    return FS_OK;
}

FSError ops_delete(Node *target, int *deleted_count)
{
    if (!target) return FS_ERR_INVALID;
    if (!target->parent) return FS_ERR_INVALID;      /* root protected */
    int n = tree_count(target);
    if (target->parent == NULL) return FS_ERR_INVALID;
    tree_detach(target);
    tree_free(target);
    if (deleted_count) *deleted_count = n;
    return FS_OK;
}

FSError ops_rename(Node *target, const char *new_name)
{
    if (!target || !new_name || !*new_name) return FS_ERR_INVALID;
    if (!target->parent) return FS_ERR_INVALID;
    if (tree_find_child(target->parent, new_name)) return FS_ERR_EXISTS;
    char *copy = dup_name(new_name);
    if (!copy) return FS_ERR_NO_SPACE;
    free(target->name);
    target->name = copy;
    target->modified = time(NULL);
    return FS_OK;
}

FSError ops_move(Node *target, Node *new_parent)
{
    /* stub: naive — real M2 adds descendant check */
    if (!target || !new_parent) return FS_ERR_INVALID;
    if (!target->parent || new_parent->type != NODE_DIR) return FS_ERR_INVALID;
    tree_detach(target);
    if (tree_attach(new_parent, target) != FS_OK) return FS_ERR_EXISTS;
    return FS_OK;
}

FSError ops_copy_subtree(const Node *src, Node *dst_parent, Node **out)
{
    (void)src; (void)dst_parent; (void)out;
    return FS_ERR_NOT_IMPLEMENTED;
}

/* ------------------------------- M3 stubs --------------------------------- */
FSError perm_parse_octal(const char *s, int *owner, int *group, int *other)
{
    if (!s) return FS_ERR_INVALID;
    size_t len = strlen(s);
    if (len == 4 && s[0] == '0') { s++; len--; }
    if (len != 3) return FS_ERR_INVALID;
    for (int i = 0; i < 3; i++)
        if (s[i] < '0' || s[i] > '7') return FS_ERR_INVALID;
    if (owner) *owner = s[0] - '0';
    if (group) *group = s[1] - '0';
    if (other) *other = s[2] - '0';
    return FS_OK;
}

void perm_format(int bits, char out[4])
{
    bits &= 7;
    out[0] = (bits & PERM_READ)  ? 'r' : '-';
    out[1] = (bits & PERM_WRITE) ? 'w' : '-';
    out[2] = (bits & PERM_EXEC)  ? 'x' : '-';
    out[3] = '\0';
}

void perm_format_node(const Node *n, char out[10])
{
    if (!n) { if (out) out[0] = '\0'; return; }
    char a[4], b[4], c[4];
    perm_format(n->perm_owner, a);
    perm_format(n->perm_group, b);
    perm_format(n->perm_other, c);
    snprintf(out, 10, "%s%s%s", a, b, c);
}

void perm_long_string(const Node *n, char out[11])
{
    if (!n) { if (out) out[0] = '\0'; return; }
    char rwx[10];
    perm_format_node(n, rwx);
    snprintf(out, 11, "%c%s", n->type == NODE_DIR ? 'd' : '-', rwx);
}

void perm_octal_string(const Node *n, char out[5])
{
    if (!n) { if (out) out[0] = '\0'; return; }
    snprintf(out, 5, "%d%d%d", n->perm_owner, n->perm_group, n->perm_other);
}

int perm_effective(const Node *n, const char *user, const char *group)
{
    if (!n) return 0;
    if (user && strcmp(user, n->owner) == 0) return n->perm_owner;
    if (group && strcmp(group, n->group) == 0) return n->perm_group;
    return n->perm_other;
}

int perm_check(const Node *n, const char *user, const char *group,
               int requested)
{
    return (perm_effective(n, user, group) & requested) == requested;
}

FSError perm_set_bits(Node *n, PermWho who, int bits)
{
    if (!n || bits < 0 || bits > 7) return FS_ERR_INVALID;
    switch (who) {
    case WHO_OWNER: n->perm_owner = bits; break;
    case WHO_GROUP: n->perm_group = bits; break;
    case WHO_OTHER: n->perm_other = bits; break;
    default: return FS_ERR_INVALID;
    }
    n->modified = time(NULL);
    return FS_OK;
}

FSError perm_toggle_bit(Node *n, PermWho who, int bit)
{
    if (!n) return FS_ERR_INVALID;
    int *p = who == WHO_OWNER ? &n->perm_owner
           : who == WHO_GROUP ? &n->perm_group
           : who == WHO_OTHER ? &n->perm_other : NULL;
    if (!p) return FS_ERR_INVALID;
    *p ^= bit;
    n->modified = time(NULL);
    return FS_OK;
}

/* ------------------------------- M4 stubs --------------------------------- */
VisitList *visit_list_create(void)
{
    VisitList *l = calloc(1, sizeof *l);
    if (!l) return NULL;
    l->capacity = 64;
    l->items = calloc((size_t)l->capacity, sizeof *l->items);
    if (!l->items) { free(l); return NULL; }
    return l;
}

FSError visit_list_append(VisitList *list, const Node *node, int depth)
{
    if (!list || !node) return FS_ERR_INVALID;
    if (list->count == list->capacity) {
        int cap = list->capacity * 2;
        VisitEntry *g = realloc(list->items, (size_t)cap * sizeof *g);
        if (!g) return FS_ERR_NO_SPACE;
        list->items = g;
        list->capacity = cap;
    }
    list->items[list->count].node  = node;
    list->items[list->count].id    = node->id;
    list->items[list->count].depth = depth;
    list->count++;
    return FS_OK;
}

void visit_list_free(VisitList *list)
{
    if (!list) return;
    free(list->items);
    free(list);
}

FSError visit_list_format(const VisitList *list, char *buf, size_t buf_size)
{
    if (!list || !buf || !buf_size) return FS_ERR_INVALID;
    size_t used = 0;
    buf[0] = '\0';
    for (int i = 0; i < list->count; i++) {
        char path[FS_PATH_MAX];
        tree_get_path(list->items[i].node, path, sizeof path);
        int n = snprintf(buf + used, buf_size - used, "%d. %s (depth %d)\n",
                         i + 1, path, list->items[i].depth);
        if (n < 0 || (size_t)n >= buf_size - used) return FS_ERR_NO_SPACE;
        used += (size_t)n;
    }
    return FS_OK;
}

static void dfs_rec(const Node *n, int depth, VisitList *out)
{
    visit_list_append(out, n, depth);
    for (int i = 0; i < n->child_count; i++)
        dfs_rec(n->children[i], depth + 1, out);
}

FSError traversal_bfs(const Node *root, VisitList *out)
{
    if (!root || !out) return FS_ERR_INVALID;
    Queue q;
    if (queue_init(&q) != FS_OK) return FS_ERR_NO_SPACE;
    queue_push(&q, root, 0);
    QueueEntry e;
    while (queue_pop(&q, &e) == FS_OK) {
        visit_list_append(out, e.node, e.depth);
        for (int i = 0; i < e.node->child_count; i++)
            queue_push(&q, e.node->children[i], e.depth + 1);
    }
    queue_free(&q);
    return FS_OK;
}

FSError traversal_dfs_preorder(const Node *root, VisitList *out)
{
    if (!root || !out) return FS_ERR_INVALID;
    dfs_rec(root, 0, out);
    return FS_OK;
}

FSError traversal_dfs_postorder(const Node *root, VisitList *out)
{
    if (!root || !out) return FS_ERR_INVALID;
    for (int i = 0; i < root->child_count; i++)
        traversal_dfs_postorder(root->children[i], out);
    visit_list_append(out, root, 0);
    return FS_OK;
}

/* ------------------------------- M5 stubs --------------------------------- */
static const char *sens[] = { "passwd", "shadow", "id_rsa", "credentials" };
static int sens_name(const char *name)
{
    for (size_t i = 0; i < sizeof sens / sizeof *sens; i++)
        if (strstr(name, sens[i])) return 1;
    return 0;
}

static void add_finding(AuditReport *r, const Node *n, const char *rule,
                        const char *desc, Severity sev, const char *msg,
                        const char *user, const char *group)
{
    if (r->count == r->capacity) {
        int cap = r->capacity * 2;
        SecurityFinding *g = realloc(r->items, (size_t)cap * sizeof *g);
        if (!g) return;
        r->items = g;
        r->capacity = cap;
    }
    SecurityFinding *f = &r->items[r->count++];
    memset(f, 0, sizeof *f);
    f->node_id   = n->id;
    tree_get_path(n, f->path, sizeof f->path);
    f->effective = perm_effective(n, user, group);
    snprintf(f->rule_id, sizeof f->rule_id, "%s", rule);
    snprintf(f->rule_desc, sizeof f->rule_desc, "%s", desc);
    snprintf(f->message, sizeof f->message, "%s", msg);
    f->severity = sev;
    switch (sev) {
    case SEV_CRITICAL: r->critical_count++; break;
    case SEV_HIGH:     r->high_count++;     break;
    case SEV_MEDIUM:   r->medium_count++;   break;
    case SEV_LOW:      r->low_count++;      break;
    default:           r->info_count++;     break;
    }
}

AuditReport *audit_run(const Node *root, const char *user, const char *group)
{
    if (!root) return NULL;
    AuditReport *r = calloc(1, sizeof *r);
    if (!r) return NULL;
    r->capacity = 32;
    r->items = calloc((size_t)r->capacity, sizeof *r->items);
    if (!r->items) { free(r); return NULL; }
    snprintf(r->audit_user, FS_WHO_MAX, "%s", user ? user : "auditor");
    snprintf(r->audit_group, FS_WHO_MAX, "%s", group ? group : "users");
    r->generated = time(NULL);

    VisitList *l = visit_list_create();
    if (!l) return r;
    traversal_bfs(root, l);
    for (int i = 0; i < l->count; i++) {
        const Node *n = l->items[i].node;
        if (n->type == NODE_FILE && (n->perm_other & PERM_WRITE))
            add_finding(r, n, "R1", "World-writable file", SEV_HIGH,
                        "File is writable by all users", user, group);
        if (n->type == NODE_DIR && (n->perm_other & PERM_WRITE))
            add_finding(r, n, "R2", "World-writable directory", SEV_HIGH,
                        "Directory is writable by all users", user, group);
        if (n->type == NODE_DIR && !(n->perm_owner & PERM_EXEC))
            add_finding(r, n, "R3", "Non-traversable directory", SEV_MEDIUM,
                        "Owner cannot enter this directory", user, group);
        if (n->type == NODE_FILE && !(n->perm_owner & PERM_EXEC))
            add_finding(r, n, "R4", "File without execute bit", SEV_LOW,
                        "File is not executable", user, group);
        if (n->type == NODE_FILE && sens_name(n->name) && n->perm_other != 0)
            add_finding(r, n, "R5", "Sensitive name exposed", SEV_CRITICAL,
                        "World-accessible credential-like file", user, group);
    }
    visit_list_free(l);
    return r;
}

void audit_report_free(AuditReport *report)
{
    if (!report) return;
    free(report->items);
    free(report);
}

FSError audit_export(const AuditReport *report, const char *filepath)
{
    if (!report || !filepath) return FS_ERR_INVALID;
    FILE *f = fopen(filepath, "w");
    if (!f) return FS_ERR_IO;
    fprintf(f, "severity,rule_id,rule,node_id,path,effective,message\n");
    for (int i = 0; i < report->count; i++) {
        const SecurityFinding *x = &report->items[i];
        char eff[10];
        perm_format_node(&(Node){ .perm_owner = (x->effective >> 6) & 7,
                                  .perm_group = (x->effective >> 3) & 7,
                                  .perm_other = x->effective & 7 }, eff);
        fprintf(f, "%s,%s,\"%s\",%d,\"%s\",\"%s\",\"%s\"\n",
                audit_severity_string(x->severity), x->rule_id, x->rule_desc,
                x->node_id, x->path, eff, x->message);
        (void)eff;
    }
    fclose(f);
    return FS_OK;
}

const char *audit_severity_string(Severity sev)
{
    switch (sev) {
    case SEV_CRITICAL: return "CRITICAL";
    case SEV_HIGH:     return "HIGH";
    case SEV_MEDIUM:   return "MEDIUM";
    case SEV_LOW:      return "LOW";
    default:           return "INFO";
    }
}

const char *audit_rule_name(const char *rule_id)
{
    if (!rule_id) return "";
    if (!strcmp(rule_id, "R1")) return "World-writable file";
    if (!strcmp(rule_id, "R2")) return "World-writable directory";
    if (!strcmp(rule_id, "R3")) return "Non-traversable directory";
    if (!strcmp(rule_id, "R4")) return "File without execute bit";
    if (!strcmp(rule_id, "R5")) return "Sensitive name exposed";
    return "Unknown rule";
}

