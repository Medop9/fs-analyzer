/* ============================================================================
 * queue.h — M4 FIFO queue  (OWNER: Member 4)
 * ----------------------------------------------------------------------------
 * Public API implemented in queue.c.
 * Shared types (Node, FSError) come from common.h.
 * ==========================================================================*/
#ifndef FSPA_QUEUE_H
#define FSPA_QUEUE_H

#include "common.h"

/* Queue of node+depth entries (FIFO, dynamic ring buffer). */
typedef struct {
    const Node *node;
    int         depth;
} QueueEntry;

typedef struct {
    QueueEntry *data;
    int         head;      /* index of the first element      */
    int         tail;      /* index of the next free slot     */
    int         count;
    int         capacity;
} Queue;

FSError queue_init(Queue *q);
void    queue_free(Queue *q);
FSError queue_push(Queue *q, const Node *node, int depth);
/* Returns FS_ERR_NOT_FOUND when empty. */
FSError queue_pop(Queue *q, QueueEntry *out);
int     queue_is_empty(const Queue *q);
int     queue_size(const Queue *q);

#endif /* FSPA_QUEUE_H */
