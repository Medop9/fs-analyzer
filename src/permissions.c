/* ============================================================================
 * permissions.c — M3 PERMISSION MANAGEMENT  (OWNER: Member 3)
 * ----------------------------------------------------------------------------
 * STUB. Replace the bodies; keep the signatures exactly as in common.h.
 * ==========================================================================*/
#include "common.h"

FSError perm_parse_octal(const char *s, int *owner, int *group, int *other)
{
    (void)s; (void)owner; (void)group; (void)other;
    return FS_ERR_NOT_IMPLEMENTED;
}

void perm_format(int bits, char out[4])
{
    (void)bits;
    if (out) out[0] = '\0';
}

void perm_format_node(const Node *n, char out[10])
{
    (void)n;
    if (out) out[0] = '\0';
}

void perm_long_string(const Node *n, char out[11])
{
    (void)n;
    if (out) out[0] = '\0';
}

void perm_octal_string(const Node *n, char out[5])
{
    (void)n;
    if (out) out[0] = '\0';
}

int perm_effective(const Node *n, const char *user, const char *group)
{
    (void)n; (void)user; (void)group;
    return 0;
}

int perm_check(const Node *n, const char *user, const char *group, int requested)
{
    (void)n; (void)user; (void)group; (void)requested;
    return 0;
}

FSError perm_set_bits(Node *n, PermWho who, int bits)
{
    (void)n; (void)who; (void)bits;
    return FS_ERR_NOT_IMPLEMENTED;
}

FSError perm_toggle_bit(Node *n, PermWho who, int bit)
{
    (void)n; (void)who; (void)bit;
    return FS_ERR_NOT_IMPLEMENTED;
}
