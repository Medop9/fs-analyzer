/* ============================================================================
 * storage.c — M6 SAVE / LOAD  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * TODO(M6): implement per contract/SAVE_FORMAT.md. This starter version is a
 * working reference for the exact format — read it, then harden:
 *   - save: BFS order (parents before children), fields joined by '|'
 *   - load: parse line -> split -> find parent by id -> create + attach
 * ==========================================================================*/
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FSError storage_save(const Node *root, const char *filepath)
{
    if (!root || !filepath) return FS_ERR_INVALID;
    FILE *f = fopen(filepath, "w");
    if (!f) return FS_ERR_IO;

    fprintf(f, "# FSPA save v1\n");
    fprintf(f, "# path|type|owner|group|po|pg|pw|size\n");

    /* DAY3: local BFS queue so SAVING never depends on M4's traversal being
     * finished. M6 must stay unblocked until integration day. */
    int cap = 64, head = 0, tail = 0;
    const Node **q = malloc((size_t)cap * sizeof *q);
    if (!q) { fclose(f); return FS_ERR_NO_SPACE; }
    q[tail++] = root;

    while (head < tail) {
        const Node *n = q[head++];
        char path[FS_PATH_MAX];
        if (tree_get_path(n, path, sizeof path) == FS_OK) {
            fprintf(f, "%s|%s|%s|%s|%d|%d|%d|%lu\n",
                    path, n->type == NODE_DIR ? "dir" : "file",
                    n->owner, n->group,
                    n->perm_owner, n->perm_group, n->perm_other,
                    (unsigned long)n->size);
        }
        for (int i = 0; i < n->child_count; i++) {
            if (tail == cap) {
                int ncap = cap * 2;
                const Node **grown = realloc((void *)q, (size_t)ncap * sizeof *q);
                if (!grown) { free((void *)q); fclose(f); return FS_ERR_NO_SPACE; }
                q = grown;
                cap = ncap;
            }
            q[tail++] = n->children[i];
        }
    }
    free((void *)q);
    fclose(f);
    return FS_OK;
}

/* Splits a line in place on '|'. Returns field count (max 8). */
static int split_fields(char *line, char *fields[8])
{
    int n = 0;
    char *p = line;
    while (n < 8) {
        fields[n++] = p;
        char *bar = strchr(p, '|');
        if (!bar) break;
        *bar = '\0';
        p = bar + 1;
    }
    return n;
}

FSError storage_load(Node **root_out, const char *filepath)
{
    if (!root_out || !filepath) return FS_ERR_INVALID;
    *root_out = NULL;

    FILE *f = fopen(filepath, "r");
    if (!f) return FS_ERR_IO;

    char line[FS_PATH_MAX + 256];
    Node *root = NULL;

    while (fgets(line, sizeof line, f)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0 || line[0] == '#') continue;

        char *fields[8];
        if (split_fields(line, fields) != 8) { fclose(f); tree_free(root); return FS_ERR_IO; }

        const char *path  = fields[0];
        const char *type  = fields[1];
        const char *owner = fields[2];
        const char *group = fields[3];
        int po = atoi(fields[4]), pg = atoi(fields[5]), pw = atoi(fields[6]);
        unsigned long size = strtoul(fields[7], NULL, 10);

        if (!root) {
            if (strcmp(path, "/") != 0) { fclose(f); return FS_ERR_IO; }
            root = tree_create_node("/", NODE_DIR, owner, group, po, pg, pw);
            if (!root) { fclose(f); return FS_ERR_NO_SPACE; }
            continue;
        }

        /* parent path = everything before the last '/' */
        char parent_path[FS_PATH_MAX];
        snprintf(parent_path, sizeof parent_path, "%s", path);
        char *slash = strrchr(parent_path, '/');
        if (!slash || slash == parent_path) {
            if (!slash) { fclose(f); tree_free(root); return FS_ERR_IO; }
            strcpy(parent_path, "/");
        } else {
            *slash = '\0';
        }
        const char *name = strrchr(path, '/') + 1;

        Node *parent = tree_find_by_path(root, parent_path);
        if (!parent || parent->type != NODE_DIR) {
            fclose(f);
            tree_free(root);
            return FS_ERR_IO;
        }
        Node *n = tree_create_node(name,
                                   strcmp(type, "dir") == 0 ? NODE_DIR : NODE_FILE,
                                   owner, group, po, pg, pw);
        if (!n) { fclose(f); tree_free(root); return FS_ERR_NO_SPACE; }
        n->size = (size_t)size;
        if (tree_attach(parent, n) != FS_OK) {
            tree_free(n);
            fclose(f);
            tree_free(root);
            return FS_ERR_IO;
        }
    }
    fclose(f);
    if (!root) return FS_ERR_IO;
    *root_out = root;
    return FS_OK;
}
