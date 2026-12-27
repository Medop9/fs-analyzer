/* ============================================================================
 * persistence.c — M6 SAVE / LOAD  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Format: docs/SAVE_FORMAT.md (frozen).
 *   Plain text, one node per line, fields separated by '|':
 *       path|type|owner|group|po|pg|pw|size
 *   Lines starting with '#' are comments.
 *   Nodes are written in BFS order (parents before children), so loading is a
 *   single pass: each line's parent is found by path in the tree built so far.
 * ==========================================================================*/
#include "persistence.h"
#include "tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------
 * Save the whole tree in BFS order.
 * --------------------------------------------------------------------------*/
FSError storage_save(const Node *root, const char *filepath)
{
    if (!root || !filepath || filepath[0] == '\0')
        return FS_ERR_INVALID;

    FILE *f = fopen(filepath, "w");
    if (!f)
        return FS_ERR_IO;

    if (fprintf(f, "# FSPA save v1\n") < 0 ||
        fprintf(f, "# path|type|owner|group|po|pg|pw|size\n") < 0) {
        fclose(f);
        return FS_ERR_IO;
    }

    int cap = 64, head = 0, tail = 0;
    const Node **q = malloc((size_t)cap * sizeof *q);
    if (!q) {
        fclose(f);
        return FS_ERR_NO_SPACE;
    }
    q[tail++] = root;

    FSError err = FS_OK;
    while (head < tail) {
        const Node *n = q[head++];

        char path[FS_PATH_MAX];
        if (tree_get_path(n, path, sizeof path) != FS_OK) {
            err = FS_ERR_IO;
            break;
        }

        if (fprintf(f, "%s|%s|%s|%s|%d|%d|%d|%lu\n",
                    path,
                    n->type == NODE_DIR ? "dir" : "file",
                    n->owner,
                    n->group,
                    n->perm_owner,
                    n->perm_group,
                    n->perm_other,
                    (unsigned long)n->size) < 0) {
            err = FS_ERR_IO;
            break;
        }

        for (int i = 0; i < n->child_count; i++) {
            if (tail == cap) {
                int ncap = cap * 2;
                const Node **grown = realloc((void *)q,
                                             (size_t)ncap * sizeof *q);
                if (!grown) {
                    free((void *)q);
                    fclose(f);
                    return FS_ERR_NO_SPACE;
                }
                q = grown;
                cap = ncap;
            }
            q[tail++] = n->children[i];
        }
    }

    free((void *)q);
    if (ferror(f))
        err = FS_ERR_IO;
    if (fclose(f) != 0)
        err = FS_ERR_IO;
    return err;
}

/* --------------------------------------------------------------------------
 * Load helpers
 * --------------------------------------------------------------------------*/

/* Split a line in place on '|'. Returns the field count (8) or 0 if the line
 * does not contain exactly 8 fields. */
static int split_fields(char *line, char *fields[8])
{
    char *p = line;

    for (int n = 0; n < 7; n++) {
        char *bar = strchr(p, '|');
        if (!bar)
            return 0;
        *bar = '\0';
        fields[n] = p;
        p = bar + 1;
    }
    if (strchr(p, '|') != NULL)
        return 0;                 /* more than 8 fields */
    fields[7] = p;
    return 8;
}

/* "0".."7" exactly one digit. */
static int valid_perm(const char *s)
{
    return s && s[0] >= '0' && s[0] <= '7' && s[1] == '\0';
}

/* Non-empty decimal number (size field). */
static int valid_size(const char *s)
{
    if (!s || s[0] == '\0')
        return 0;
    for (; *s; s++) {
        if (*s < '0' || *s > '9')
            return 0;
    }
    return 1;
}

/* --------------------------------------------------------------------------
 * Load a tree from a save file. Root is created fresh; *root_out owned by
 * caller. Any malformed line or attach failure frees partial state and
 * returns FS_ERR_IO.
 * --------------------------------------------------------------------------*/
FSError storage_load(Node **root_out, const char *filepath)
{
    if (!root_out || !filepath || filepath[0] == '\0')
        return FS_ERR_INVALID;
    *root_out = NULL;

    FILE *f = fopen(filepath, "r");
    if (!f)
        return FS_ERR_IO;

    char line[FS_PATH_MAX + 512];
    Node *root = NULL;

    while (fgets(line, sizeof line, f)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0 || line[0] == '#')
            continue;

        char *fields[8];
        if (split_fields(line, fields) != 8) {
            fclose(f);
            tree_free(root);
            return FS_ERR_IO;
        }

        const char *path = fields[0];
        const char *type = fields[1];

        if (path[0] != '/' ||
            (strcmp(type, "dir") != 0 && strcmp(type, "file") != 0) ||
            !valid_perm(fields[4]) ||
            !valid_perm(fields[5]) ||
            !valid_perm(fields[6]) ||
            !valid_size(fields[7])) {
            fclose(f);
            tree_free(root);
            return FS_ERR_IO;
        }

        char *endp = NULL;
        unsigned long size = strtoul(fields[7], &endp, 10);
        if (!endp || *endp != '\0') {
            fclose(f);
            tree_free(root);
            return FS_ERR_IO;
        }

        int po = fields[4][0] - '0';
        int pg = fields[5][0] - '0';
        int pw = fields[6][0] - '0';
        NodeType ntype = (strcmp(type, "dir") == 0) ? NODE_DIR : NODE_FILE;

        if (!root) {
            if (strcmp(path, "/") != 0 || ntype != NODE_DIR) {
                fclose(f);
                return FS_ERR_IO;
            }
            root = tree_create_node("/", NODE_DIR, fields[2], fields[3],
                                    po, pg, pw);
            if (!root) {
                fclose(f);
                return FS_ERR_NO_SPACE;
            }
            continue;
        }

        const char *slash = strrchr(path, '/');
        if (!slash || slash[1] == '\0') {
            fclose(f);
            tree_free(root);
            return FS_ERR_IO;
        }
        const char *name = slash + 1;

        char parent_path[FS_PATH_MAX];
        snprintf(parent_path, sizeof parent_path, "%s", path);
        char *pslash = strrchr(parent_path, '/');
        if (pslash == parent_path)
            strcpy(parent_path, "/");
        else
            *pslash = '\0';

        Node *parent = tree_find_by_path(root, parent_path);
        if (!parent || parent->type != NODE_DIR) {
            fclose(f);
            tree_free(root);
            return FS_ERR_IO;
        }

        Node *n = tree_create_node(name, ntype, fields[2], fields[3],
                                   po, pg, pw);
        if (!n) {
            fclose(f);
            tree_free(root);
            return FS_ERR_NO_SPACE;
        }
        n->size = (size_t)size;

        if (tree_attach(parent, n) != FS_OK) {
            tree_free(n);
            fclose(f);
            tree_free(root);
            return FS_ERR_IO;
        }
    }

    if (ferror(f)) {
        fclose(f);
        tree_free(root);
        return FS_ERR_IO;
    }
    fclose(f);

    if (!root)
        return FS_ERR_IO;

    *root_out = root;
    return FS_OK;
}
