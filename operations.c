/* ============================================================================
 * operations.c — M2 FILE & DIRECTORY OPERATIONS  (OWNER: Member 2)
 * ----------------------------------------------------------------------------
 * STUB. Replace the bodies; keep the signatures exactly as in common.h.
 * ==========================================================================*/
#include "common.h"

FSError ops_add(Node *parent, const char *name, NodeType type,
                const char *owner, const char *group, Node **out)
{
    (void)parent; (void)name; (void)type; (void)owner; (void)group; (void)out;
    return FS_ERR_NOT_IMPLEMENTED;
}

FSError ops_delete(Node *target, int *deleted_count)
{
    (void)target; (void)deleted_count;
    return FS_ERR_NOT_IMPLEMENTED;
}

FSError ops_rename(Node *target, const char *new_name)
{
    (void)target; (void)new_name;
    return FS_ERR_NOT_IMPLEMENTED;
}

FSError ops_move(Node *target, Node *new_parent)
{
    (void)target; (void)new_parent;
    return FS_ERR_NOT_IMPLEMENTED;
}

FSError ops_copy_subtree(const Node *src, Node *dst_parent, Node **out)
{
    (void)src; (void)dst_parent; (void)out;
    return FS_ERR_NOT_IMPLEMENTED;
}
