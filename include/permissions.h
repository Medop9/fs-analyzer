/* ============================================================================
 * permissions.h — M3 permissions  (OWNER: Member 3)
 * ----------------------------------------------------------------------------
 * Public API implemented in permissions.c.
 * Shared types (Node, FSError, PermWho, PERM_* bits) come from common.h.
 * ==========================================================================*/
#ifndef FSPA_PERMISSIONS_H
#define FSPA_PERMISSIONS_H

#include "common.h"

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

#endif /* FSPA_PERMISSIONS_H */
