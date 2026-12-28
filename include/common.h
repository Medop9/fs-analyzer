/* ============================================================================
 *  common.h — SHARED TYPES & CONSTANTS  (FROZEN — change only by team agreement)
 * ============================================================================
 *  File System Permission & Directory Traversal Analyzer
 *
 *  This header contains ONLY the types and constants shared by all modules:
 *  error codes, the Node tree type, name/path limits and permission bits.
 *
 *  Every module declares its own public functions in its own header:
 *
 *      M1 tree.h        : tree_* and fs_error_string        (tree.c)
 *      M2 operations.h  : ops_*                             (operations.c)
 *      M3 permissions.h : perm_*                            (permissions.c)
 *      M4 queue.h       : queue_*                           (queue.c)
 *         traversal.h   : traversal_* and visit_list_*      (traversal.c)
 *      M5 audit.h       : audit_*                           (audit.c)
 *      M6 dataset.h     : dataset_*                         (dataset.c)
 *         persistence.h : storage_*                         (persistence.c)
 *         gui.h         : ui_run                            (gui.c)
 *
 *  Module headers include this file. Each .c file includes its own module
 *  header plus the headers of the modules whose functions it calls.
 *
 *  RULES
 *   1. Do not add/remove/change shared fields or constants without a team vote.
 *   2. Do not duplicate code: if a module function exists, CALL it.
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

#endif /* FSPA_COMMON_H */
