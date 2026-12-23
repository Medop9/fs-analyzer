#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>
#include <stddef.h>

#define MAX_NAME_LEN  128
#define MAX_OWNER_LEN 64
#define MAX_PATH_LEN  2048

/* Permission bitmasks */
#define PERM_NONE  0
#define PERM_EXEC  1
#define PERM_WRITE 2
#define PERM_READ  4

typedef enum {
    STATUS_OK = 0,
    ERR_NULL_ARG,
    ERR_MEMORY,
    ERR_NOT_FOUND,
    ERR_ALREADY_EXISTS,
    ERR_NOT_DIRECTORY,
    ERR_INVALID_NAME,
    ERR_INVALID_MOVE,
    ERR_PROTECTED_ROOT,
    ERR_PERMISSION_DENIED,
    ERR_INVALID_PERMISSION,
    ERR_BUFFER_TOO_SMALL
} StatusCode;

typedef enum {
    NODE_FILE = 0,
    NODE_DIR  = 1
} NodeType;

typedef struct Node {
    int id;
    char name[MAX_NAME_LEN];
    NodeType type;
    unsigned long size;

    char owner[MAX_OWNER_LEN];
    char group[MAX_OWNER_LEN];
    int perm_owner;   /* 0..7 */
    int perm_group;   /* 0..7 */
    int perm_other;   /* 0..7 */

    struct Node *parent;
    struct Node *first_child;
    struct Node *next_sibling;
} Node;

typedef struct FileTree {
    Node *root;
    int next_id;
    int node_count;
} FileTree;

#endif