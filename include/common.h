/* ============================================================================
 *  common.h — THE SHARED CONTRACT  (FROZEN — change only by team agreement)
 * ============================================================================
 *  File System Permission & Directory Traversal Analyzer
 *
 *  EVERY module includes this file and ONLY this file for shared types.
 *  Ownership map (as decided in the project plan):
 *
 *      M1 tree.c        : tree_*  functions
 *      M2 operations.c  : ops_*   functions
 *      M3 permissions.c : perm_*  functions
 *      M4 traversal.c   : traversal_* ; queue.c : queue_* functions
 *      M5 audit.c       : audit_* functions
 *      M6 main/ui        : dataset_* / storage_* / ui_run
 *
 *  RULES
 *   1. Do not add/remove/change fields or prototypes without a team vote.
 *   2. Do not deduplicate code: if a function exists here, CALL it.
 *   3. Every module function returns FSError unless documented otherwise.
 *   4. No module may touch the real file system (no chmod/chown/rename/
 *      unlink/mkdir syscalls). All state lives in the in-memory tree.
 * ==========================================================================*/
#ifndef FSPA_COMMON_H
#define FSPA_COMMON_H

#include <stddef.h>
#include <time.h>

/* ---------------------------------------------------------------------------
 * Error / status codes — returned by every mutating function.
 * -------------------------------------------------------------------------*/
typedef enum {
    FS_OK = 0,                 /* success                                   */
    FS_ERR_INVALID,            /* NULL argument / malformed name / bad bits */
    FS_ERR_EXISTS,             /* sibling with the same name already exists */
    FS_ERR_NOT_FOUND,          /* node/path not found                       */
    FS_ERR_NO_SPACE,           /* allocation or caller buffer too small     */
    FS_ERR_IS_DESCENDANT,      /* illegal move: dir into itself/descendant  */
    FS_ERR_NOT_DIR,            /* operation requires a directory            */
    FS_ERR_IS_DIR,             /* operation requires a file                 */
    FS_ERR_IO,                 /* file input/output problem (save/load)     */
    FS_ERR_NOT_IMPLEMENTED     /* stub placeholder                          */
} FSError;

/* Human-readable description of an error code (implemented in tree.c). */
const char *fs_error_string(FSError err);

/* ---------------------------------------------------------------------------
 * Node — THE single shared node type (rule #1 of the project).
 * -------------------------------------------------------------------------*/
typedef enum {
    NODE_FILE = 0,
    NODE_DIR  = 1
} NodeType;

#define FS_NAME_MAX 256            /* max name length incl. NUL */
#define FS_WHO_MAX  32             /* owner/group name length   */
#define FS_PATH_MAX 4096           /* absolute path buffer size */

typedef struct Node {
    int           id;              /* unique, immutable, never reused        */
    char         *name;            /* heap string; root's name is "/"        */
    NodeType      type;            /* NODE_FILE or NODE_DIR                  */
    struct Node  *parent;          /* NULL only for the root                 */
    struct Node **children;        /* dynamic array; dirs only (may be NULL) */
    int           child_count;
    int           child_capacity;

    char          owner[FS_WHO_MAX];
    char          group[FS_WHO_MAX];

    int           perm_owner;      /* 0..7   r=4 w=2 x=1                     */
    int           perm_group;
    int           perm_other;

    size_t        size;            /* simulated size in bytes                */
    time_t        created;
    time_t        modified;
} Node;

/* Permission bit constants (M3 also exposes them for the UI). */
#define PERM_READ    4
#define PERM_WRITE   2
#define PERM_EXEC    1
#define PERM_ALL     7

typedef enum {
    WHO_OWNER = 0,
    WHO_GROUP = 1,
    WHO_OTHER = 2
} PermWho;

/* ===========================================================================
 *  M1 — TREE DATA STRUCTURE  (tree.c)                        OWNER: Member 1
 * =========================================================================*/

/* Create a detached node (no parent yet). Returns NULL on invalid args/oom.
 * `name` may be NULL only for the root (callers pass "/" explicitly). */
Node  *tree_create_node(const char *name, NodeType type,
                        const char *owner, const char *group,
                        int perm_owner, int perm_group, int perm_other);

/* Recursively free a node and its whole subtree. NULL-safe. */
void   tree_free(Node *root);

/* Attach `child` under `parent` (parent must be a dir, child detached,
 * no sibling with the same name). Children stay sorted by name (strcmp). */
FSError tree_attach(Node *parent, Node *child);

/* Unlink `child` from its parent; the node stays alive (used by move). */
FSError tree_detach(Node *child);

/* Lookups (read-only). All accept NULL root safely (return NULL). */
Node   *tree_find_by_id(Node *root, int id);
Node   *tree_find_child(Node *parent, const char *name);
Node   *tree_find_by_path(Node *root, const char *path);  /* "/a/b" */

/* Build the absolute path of `node` into `buf`. FS_ERR_NO_SPACE if too small. */
FSError tree_get_path(const Node *node, char *buf, size_t buf_size);

/* Stats. */
int     tree_count(const Node *root);       /* nodes in subtree, 0 if NULL */
int     tree_depth(const Node *root);       /* root alone = 0              */

/* Terminal debug dump (M1 proof-of-work; also used by tests). */
void    tree_print(const Node *root, int indent);

/* ===========================================================================
 *  M2 — FILE & DIRECTORY OPERATIONS  (operations.c)          OWNER: Member 2
 * =========================================================================*/

/* Create + attach a node under `parent`. On success *out (if non-NULL) is the
 * new node. Validates: parent is dir, name non-empty, no '/', not "." / "..",
 * length < FS_NAME_MAX, no sibling clash. */
FSError ops_add(Node *parent, const char *name, NodeType type,
                const char *owner, const char *group, Node **out);

/* Delete `target` (and its whole subtree if a dir). Root cannot be deleted.
 * *deleted_count (if non-NULL) receives the number of nodes removed. */
FSError ops_delete(Node *target, int *deleted_count);

/* Rename in place. Root cannot be renamed. Same name rules as ops_add. */
FSError ops_rename(Node *target, const char *new_name);

/* Move `target` under `new_parent`.
 * Refuses: root, non-dir destination, moving a dir into itself or one of its
 * descendants (FS_ERR_IS_DESCENDANT), name clash in destination. */
FSError ops_move(Node *target, Node *new_parent);

/* Deep-copy `src` (with fresh ids) under `dst_parent`. Optional feature. */
FSError ops_copy_subtree(const Node *src, Node *dst_parent, Node **out);

/* ===========================================================================
 *  M3 — PERMISSIONS  (permissions.c)                         OWNER: Member 3
 * =========================================================================*/

/* Parse "755" or "0755" into three 0..7 values. Any out-param may be NULL. */
FSError perm_parse_octal(const char *s, int *owner, int *group, int *other);

/* Format 3 bits -> "r-x" (4 chars incl. NUL). */
void     perm_format(int bits, char out[4]);

/* Format the three triplets -> "rwxr-x---" (10 chars incl. NUL). */
void     perm_format_node(const Node *n, char out[10]);

/* Format like ls -l -> "-rwxr-x---" or "drwxr-x---" (11 chars incl. NUL). */
void     perm_long_string(const Node *n, char out[11]);

/* Format as octal -> "644" (5 chars incl. NUL). */
void     perm_octal_string(const Node *n, char out[5]);

/* Effective bits for (user, group): owner > group > other precedence. */
int      perm_effective(const Node *n, const char *user, const char *group);

/* 1 if effective rights contain ALL bits of `requested`, else 0. */
int      perm_check(const Node *n, const char *user, const char *group,
                    int requested);

/* Set/replace a triplet. who: WHO_OWNER/WHO_GROUP/WHO_OTHER; bits 0..7. */
FSError perm_set_bits(Node *n, PermWho who, int bits);

/* Toggle one bit (PERM_READ/WRITE/EXEC) of a triplet. */
FSError perm_toggle_bit(Node *n, PermWho who, int bit);

/* ===========================================================================
 *  M4 — BFS / DFS  (traversal.c + queue.c)                   OWNER: Member 4
 * =========================================================================*/

typedef struct {
    const Node *node;   /* visited node (do not free through this pointer) */
    int         id;     /* node->id, convenience for UI                    */
    int         depth;  /* 0 for root                                      */
} VisitEntry;

typedef struct {
    VisitEntry *items;
    int         count;
    int         capacity;
} VisitList;

/* Allocate an empty visit list; NULL on failure. */
VisitList *visit_list_create(void);
/* Append (used by M4 internally and by M6 to build filtered lists). */
FSError    visit_list_append(VisitList *list, const Node *node, int depth);
void       visit_list_free(VisitList *list);
/* Format "id:path (depth)" lines into a caller buffer, one per line. */
FSError    visit_list_format(const VisitList *list, char *buf, size_t buf_size);

/* BFS (FIFO). DFS preorder (stack or recursion — document your choice). */
FSError    traversal_bfs(const Node *root, VisitList *out);
FSError    traversal_dfs_preorder(const Node *root, VisitList *out);
FSError    traversal_dfs_postorder(const Node *root, VisitList *out);

/* Queue of node+depth entries (FIFO, dynamic ring buffer). */
typedef struct {
    const Node *node;
    int         depth;
} QueueEntry;

typedef struct {
    QueueEntry *data;
    int         head;      /* index of the first element      */
    int         tail;      /* index of the next free slot     */
    int         count;
    int         capacity;
} Queue;

FSError queue_init(Queue *q);
void    queue_free(Queue *q);
FSError queue_push(Queue *q, const Node *node, int depth);
/* Returns FS_ERR_NOT_FOUND when empty. */
FSError queue_pop(Queue *q, QueueEntry *out);
int     queue_is_empty(const Queue *q);
int     queue_size(const Queue *q);

/* ===========================================================================
 *  M5 — SECURITY AUDIT  (audit.c)                            OWNER: Member 5
 * =========================================================================*/

typedef enum {
    SEV_INFO = 0,
    SEV_LOW,
    SEV_MEDIUM,
    SEV_HIGH,
    SEV_CRITICAL
} Severity;

typedef struct {
    int      node_id;
    char     path[FS_PATH_MAX];       /* absolute path of the affected node  */
    int      effective;               /* effective bits of audit user        */
    char     rule_id[8];              /* "R1".."R5"                          */
    char     rule_desc[128];          /* short rule name                     */
    Severity severity;
    char     message[192];            /* human-readable finding              */
} SecurityFinding;

typedef struct {
    SecurityFinding *items;
    int              count;
    int              capacity;
    int              critical_count;
    int              high_count;
    int              medium_count;
    int              low_count;
    int              info_count;
    char             audit_user[FS_WHO_MAX];
    char             audit_group[FS_WHO_MAX];
    time_t           generated;
} AuditReport;

/* Scan the tree and return a new report (NULL on allocation failure).
 * MUST be read-only: the audit never modifies the tree. */
AuditReport *audit_run(const Node *root, const char *user, const char *group);

void audit_report_free(AuditReport *report);

/* Export to .csv (machine-readable) or .md (human-readable), decided by
 * extension. Returns FS_ERR_IO on write failure. */
FSError audit_export(const AuditReport *report, const char *filepath);

const char *audit_severity_string(Severity sev);
const char *audit_rule_name(const char *rule_id);   /* "R1" -> description */

/* ===========================================================================
 *  M6 — DATASETS, PERSISTENCE, APPLICATION ENTRY POINT        OWNER: Member 6
 * =========================================================================*/

typedef enum {
    SHAPE_SHALLOW_WIDE = 0,   /* few levels, many children (fan-out)        */
    SHAPE_DEEP_NARROW,        /* long chain, few children per level         */
    SHAPE_RANDOM              /* pseudo-random mixture                      */
} DatasetShape;

/* Populate an EMPTY tree rooted at `root` with approximately `node_count`
 * nodes (root included). Deterministic for a given seed. */
FSError dataset_generate(Node *root, int node_count, DatasetShape shape,
                         unsigned seed);

/* Save the tree (format: contract/SAVE_FORMAT.md). */
FSError storage_save(const Node *root, const char *filepath);

/* Load a tree from file. On success *root_out is a NEW root owned by caller. */
FSError storage_load(Node **root_out, const char *filepath);

/* Run the GTK application (implemented in main.c + ui.c). */
int ui_run(int argc, char **argv);

#endif /* FSPA_COMMON_H */
