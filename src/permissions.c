
/* ============================================================================
 * permissions.c — M3 PERMISSION MANAGEMENT (OWNER: Member 3)
 * ----------------------------------------------------------------------------
 * Complete implementation of the shared permission contract.
 * ==========================================================================*/

#include "permissions.h"
#include <string.h>

/* ---------------------------------------------------------------------------
 * Internal helper: return the address of the selected permission triplet.
 * -------------------------------------------------------------------------*/
static int *perm_get_slot(Node *n, PermWho who)
{
    if (n == NULL)
        return NULL;

    switch (who) {
    case WHO_OWNER:
        return &n->perm_owner;

    case WHO_GROUP:
        return &n->perm_group;

    case WHO_OTHER:
        return &n->perm_other;

    default:
        return NULL;
    }
}

/* ---------------------------------------------------------------------------
 * Parse "755" or "0755" into three permission values (0..7).
 * -------------------------------------------------------------------------*/
FSError perm_parse_octal(const char *s, int *owner, int *group, int *other)
{
    size_t len;
    int start;
    int o, g, ot;

    if (s == NULL)
        return FS_ERR_INVALID;

    len = strlen(s);

    if (len == 3)
        start = 0;
    else if (len == 4 && s[0] == '0')
        start = 1;
    else
        return FS_ERR_INVALID;

    if (s[start] < '0' || s[start] > '7' ||
        s[start + 1] < '0' || s[start + 1] > '7' ||
        s[start + 2] < '0' || s[start + 2] > '7')
        return FS_ERR_INVALID;

    o  = s[start] - '0';
    g  = s[start + 1] - '0';
    ot = s[start + 2] - '0';

    if (owner != NULL) *owner = o;
    if (group != NULL) *group = g;
    if (other != NULL) *other = ot;

    return FS_OK;
}

/* ---------------------------------------------------------------------------
 * Format permission bits into a 3-character string.
 * Example: 5 -> "r-x"
 * -------------------------------------------------------------------------*/
void perm_format(int bits, char out[4])
{
    if (out == NULL)
        return;

    bits &= PERM_ALL;

    out[0] = (bits & PERM_READ)  ? 'r' : '-';
    out[1] = (bits & PERM_WRITE) ? 'w' : '-';
    out[2] = (bits & PERM_EXEC)  ? 'x' : '-';
    out[3] = '\0';
}

/* ---------------------------------------------------------------------------
 * Format all three permission triplets.
 * Example: "rwxr-x---"
 * -------------------------------------------------------------------------*/
void perm_format_node(const Node *n, char out[10])
{
    if (out == NULL)
        return;

    if (n == NULL) {
        out[0] = '\0';
        return;
    }

    perm_format(n->perm_owner, out);
    perm_format(n->perm_group, out + 3);
    perm_format(n->perm_other, out + 6);
}

/* ---------------------------------------------------------------------------
 * Format permissions like Linux ls -l.
 * File example:      "-rw-r--r--"
 * Directory example: "drwxr-xr-x"
 * -------------------------------------------------------------------------*/
void perm_long_string(const Node *n, char out[11])
{
    if (out == NULL)
        return;

    if (n == NULL) {
        out[0] = '\0';
        return;
    }

    out[0] = (n->type == NODE_DIR) ? 'd' : '-';

    perm_format_node(n, out + 1);
}

/* ---------------------------------------------------------------------------
 * Format permissions in octal notation.
 * Example: 6,4,4 -> "644"
 * -------------------------------------------------------------------------*/
void perm_octal_string(const Node *n, char out[5])
{
    if (out == NULL)
        return;

    if (n == NULL) {
        out[0] = '\0';
        return;
    }

    out[0] = (char)('0' + (n->perm_owner & PERM_ALL));
    out[1] = (char)('0' + (n->perm_group & PERM_ALL));
    out[2] = (char)('0' + (n->perm_other & PERM_ALL));
    out[3] = '\0';
}

/* ---------------------------------------------------------------------------
 * Calculate effective permissions.
 * Precedence: OWNER > GROUP > OTHER.
 * -------------------------------------------------------------------------*/
int perm_effective(const Node *n, const char *user, const char *group)
{
    if (n == NULL)
        return 0;

    /* Owner permissions have priority. */
    if (user != NULL && strcmp(user, n->owner) == 0)
        return n->perm_owner & PERM_ALL;

    /* Group permissions if the user is not the owner. */
    if (group != NULL && strcmp(group, n->group) == 0)
        return n->perm_group & PERM_ALL;

    /* Otherwise, use permissions for everyone else. */
    return n->perm_other & PERM_ALL;
}

/* ---------------------------------------------------------------------------
 * Check whether the effective permissions contain ALL requested bits.
 * Returns 1 if allowed, 0 otherwise.
 * -------------------------------------------------------------------------*/
int perm_check(const Node *n, const char *user,
               const char *group, int requested)
{
    int effective;

    if (n == NULL)
        return 0;

    if (requested < 0 || (requested & ~PERM_ALL) != 0)
        return 0;

    effective = perm_effective(n, user, group);

    return (effective & requested) == requested;
}

/* ---------------------------------------------------------------------------
 * Set/replace a complete permission triplet.
 * -------------------------------------------------------------------------*/
FSError perm_set_bits(Node *n, PermWho who, int bits)
{
    int *slot;

    if (n == NULL || bits < 0 || bits > PERM_ALL)
        return FS_ERR_INVALID;

    slot = perm_get_slot(n, who);

    if (slot == NULL)
        return FS_ERR_INVALID;

    *slot = bits;

    n->modified = time(NULL);

    return FS_OK;
}

/* ---------------------------------------------------------------------------
 * Toggle one permission bit: READ, WRITE or EXEC.
 * -------------------------------------------------------------------------*/
FSError perm_toggle_bit(Node *n, PermWho who, int bit)
{
    int *slot;

    if (n == NULL)
        return FS_ERR_INVALID;

    if (bit != PERM_READ &&
        bit != PERM_WRITE &&
        bit != PERM_EXEC)
        return FS_ERR_INVALID;

    slot = perm_get_slot(n, who);

    if (slot == NULL)
        return FS_ERR_INVALID;

    *slot = ((*slot & PERM_ALL) ^ bit);

    n->modified = time(NULL);

    return FS_OK;
}
