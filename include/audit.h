
#ifndef AUDIT_H
#define AUDIT_H

#include "common.h"
#include "tree.h"

typedef struct AuditFinding
{
    int node_id;
    char path[MAX_PATH_LEN];

    int perm_owner;
    int perm_group;
    int perm_other;

    char rule[128];
    char severity[16];

    struct AuditFinding *next;

} AuditFinding;

void audit_init(void);

void audit_tree(const FileTree *tree);

void audit_check_node(const Node *node);

void audit_display_report(void);

void audit_clear(void);

#endif
