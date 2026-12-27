/* ============================================================================
 * traversal.h — M4 BFS/DFS traversal  (OWNER: Member 4)
 * ----------------------------------------------------------------------------
 * Public API implemented in traversal.c.
 * Shared types (Node, FSError) come from common.h.
 * ==========================================================================*/
#ifndef FSPA_TRAVERSAL_H
#define FSPA_TRAVERSAL_H

#include "common.h"

typedef struct {
    const Node *node;   /* visited node (do not free through this pointer) */
    int         id;     /* node->id, convenience for UI                    */
    int         depth;  /* 0 for root                                      */
} VisitEntry;

typedef struct {
    VisitEntry *items;
    int         count;
    int         capacity;
} VisitList;

/* Allocate an empty visit list; NULL on failure. */
VisitList *visit_list_create(void);
/* Append (used by M4 internally and by M6 to build filtered lists). */
FSError    visit_list_append(VisitList *list, const Node *node, int depth);
void       visit_list_free(VisitList *list);
/* Format "id:path (depth)" lines into a caller buffer, one per line. */
FSError    visit_list_format(const VisitList *list, char *buf, size_t buf_size);

/* BFS (FIFO). DFS preorder (stack or recursion — document your choice). */
FSError    traversal_bfs(const Node *root, VisitList *out);
FSError    traversal_dfs_preorder(const Node *root, VisitList *out);
FSError    traversal_dfs_postorder(const Node *root, VisitList *out);

#endif /* FSPA_TRAVERSAL_H */
