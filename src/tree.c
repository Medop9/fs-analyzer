#include "tree.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FileTree *tree_create(void) {
    FileTree *tree = (FileTree *)malloc(sizeof(FileTree));
    if (!tree) {
        return NULL;
    }

    tree->next_id = 1;
    tree->node_count = 0;
    tree->root = tree_create_node(tree, "/", NODE_DIR);
    if (!tree->root) {
        free(tree);
        return NULL;
    }

    return tree;
}

void tree_destroy(FileTree *tree) {
    if (!tree) {
        return;
    }
    tree_free_subtree(tree, tree->root);
    free(tree);
}

Node *tree_create_node(FileTree *tree, const char *name, NodeType type) {
    if (!tree || !name || name[0] == '\0' || strlen(name) >= MAX_NAME_LEN) {
        return NULL;
    }

    Node *node = (Node *)calloc(1, sizeof(Node));
    if (!node) {
        return NULL;
    }

    node->id = tree->next_id++;
    strncpy(node->name, name, MAX_NAME_LEN - 1);
    node->name[MAX_NAME_LEN - 1] = '\0';
    node->type = type;
    node->size = 0;

    strncpy(node->owner, "root", MAX_OWNER_LEN - 1);
    strncpy(node->group, "root", MAX_OWNER_LEN - 1);

    if (type == NODE_DIR) {
        node->perm_owner = 7;
        node->perm_group = 5;
        node->perm_other = 5;
    } else {
        node->perm_owner = 6;
        node->perm_group = 4;
        node->perm_other = 4;
    }

    node->parent = NULL;
    node->first_child = NULL;
    node->next_sibling = NULL;

    tree->node_count++;
    return node;
}

StatusCode tree_attach_child(Node *parent, Node *child) {
    if (!parent || !child) {
        return ERR_NULL_ARG;
    }
    if (parent->type != NODE_DIR) {
        return ERR_NOT_DIRECTORY;
    }
    if (child->parent != NULL) {
        return ERR_INVALID_MOVE;
    }
    if (tree_find_child(parent, child->name) != NULL) {
        return ERR_ALREADY_EXISTS;
    }

    child->parent = parent;
    child->next_sibling = NULL;

    if (parent->first_child == NULL) {
        parent->first_child = child;
    } else {
        Node *curr = parent->first_child;
        while (curr->next_sibling != NULL) {
            curr = curr->next_sibling;
        }
        curr->next_sibling = child;
    }

    return STATUS_OK;
}

StatusCode tree_detach_child(Node *child) {
    if (!child) {
        return ERR_NULL_ARG;
    }
    if (child->parent == NULL) {
        return ERR_PROTECTED_ROOT;
    }

    Node *parent = child->parent;
    if (parent->first_child == child) {
        parent->first_child = child->next_sibling;
    } else {
        Node *prev = parent->first_child;
        while (prev != NULL && prev->next_sibling != child) {
            prev = prev->next_sibling;
        }
        if (prev != NULL) {
            prev->next_sibling = child->next_sibling;
        }
    }

    child->parent = NULL;
    child->next_sibling = NULL;
    return STATUS_OK;
}

void tree_free_subtree(FileTree *tree, Node *node) {
    if (!node) {
        return;
    }

    Node *curr = node->first_child;
    while (curr != NULL) {
        Node *next = curr->next_sibling;
        tree_free_subtree(tree, curr);
        curr = next;
    }

    if (tree && tree->node_count > 0) {
        tree->node_count--;
    }
    free(node);
}

Node *tree_find_child(const Node *parent, const char *name) {
    if (!parent || !name || parent->type != NODE_DIR) {
        return NULL;
    }

    Node *curr = parent->first_child;
    while (curr != NULL) {
        if (strcmp(curr->name, name) == 0) {
            return curr;
        }
        curr = curr->next_sibling;
    }
    return NULL;
}

static Node *find_by_id_recursive(const Node *node, int id) {
    if (!node) {
        return NULL;
    }
    if (node->id == id) {
        return (Node *)node;
    }

    Node *found = find_by_id_recursive(node->first_child, id);
    if (found) {
        return found;
    }
    return find_by_id_recursive(node->next_sibling, id);
}

Node *tree_find_by_id(const FileTree *tree, int id) {
    if (!tree || !tree->root) {
        return NULL;
    }
    return find_by_id_recursive(tree->root, id);
}

Node *tree_find_by_path(const FileTree *tree, const char *path) {
    if (!tree || !tree->root || !path || path[0] != '/') {
        return NULL;
    }
    if (strcmp(path, "/") == 0) {
        return tree->root;
    }

    size_t len = strlen(path);
    if (len >= MAX_PATH_LEN) {
        return NULL;
    }

    char path_copy[MAX_PATH_LEN];
    strcpy(path_copy, path);

    Node *curr = tree->root;
    char *token = strtok(path_copy, "/");
    while (token != NULL) {
        if (curr->type != NODE_DIR) {
            return NULL;
        }
        curr = tree_find_child(curr, token);
        if (!curr) {
            return NULL;
        }
        token = strtok(NULL, "/");
    }

    return curr;
}

StatusCode tree_get_path(const Node *node, char *out_buf, size_t buf_size) {
    if (!node || !out_buf) {
        return ERR_NULL_ARG;
    }
    if (buf_size == 0) {
        return ERR_BUFFER_TOO_SMALL;
    }

    if (node->parent == NULL) {
        if (buf_size < 2) {
            return ERR_BUFFER_TOO_SMALL;
        }
        strcpy(out_buf, "/");
        return STATUS_OK;
    }

    const Node *chain[MAX_PATH_LEN / 2];
    int depth = 0;
    const Node *curr = node;

    while (curr != NULL && curr->parent != NULL) {
        if (depth >= (int)(MAX_PATH_LEN / 2)) {
            return ERR_BUFFER_TOO_SMALL;
        }
        chain[depth++] = curr;
        curr = curr->parent;
    }

    size_t pos = 0;
    for (int i = depth - 1; i >= 0; i--) {
        size_t name_len = strlen(chain[i]->name);
        if (pos + 1 + name_len >= buf_size) {
            out_buf[0] = '\0';
            return ERR_BUFFER_TOO_SMALL;
        }
        out_buf[pos++] = '/';
        memcpy(out_buf + pos, chain[i]->name, name_len);
        pos += name_len;
    }
    out_buf[pos] = '\0';

    return STATUS_OK;
}

bool tree_is_descendant(const Node *ancestor, const Node *node) {
    if (!ancestor || !node) {
        return false;
    }

    const Node *curr = node;
    while (curr != NULL) {
        if (curr == ancestor) {
            return true;
        }
        curr = curr->parent;
    }
    return false;
}

static void print_recursive(const Node *node, int depth) {
    if (!node) {
        return;
    }

    for (int i = 0; i < depth; i++) {
        printf("  ");
    }
    printf("%s %s (id=%d, %d%d%d, %s:%s)\n",
           node->type == NODE_DIR ? "[DIR]" : "[FILE]",
           node->name,
           node->id,
           node->perm_owner,
           node->perm_group,
           node->perm_other,
           node->owner,
           node->group);

    print_recursive(node->first_child, depth + 1);
    print_recursive(node->next_sibling, depth);
}

void tree_print(const FileTree *tree) {
    if (!tree || !tree->root) {
        printf("(empty tree)\n");
        return;
    }
    print_recursive(tree->root, 0);
}