/* ============================================================================
 * queue.c — M4 FIFO QUEUE  (OWNER: Member 4)
 * ----------------------------------------------------------------------------
 * STUB: linear grow-only queue (compacts when tail hits capacity). This is a
 * safe baseline other modules can already use; Member 4 upgrades it to a
 * proper ring buffer, adds the unit tests, and documents memory growth.
 * ==========================================================================*/
#include "common.h"

#include <stdlib.h>

FSError queue_init(Queue *q)
{
    if (!q) return FS_ERR_INVALID;
    q->data = malloc(8 * sizeof *q->data);
    if (!q->data) return FS_ERR_NO_SPACE;
    q->head = 0;
    q->tail = 0;
    q->count = 0;
    q->capacity = 8;
    return FS_OK;
}

void queue_free(Queue *q)
{
    if (!q) return;
    free(q->data);
    q->data = NULL;
    q->head = q->tail = q->count = q->capacity = 0;
}

FSError queue_push(Queue *q, const Node *node, int depth)
{
    if (!q || !q->data) return FS_ERR_INVALID;
    if (q->tail == q->capacity) {
        if (q->head > 0) {                    /* compact */
            for (int i = 0; i < q->count; i++)
                q->data[i] = q->data[q->head + i];
            q->head = 0;
            q->tail = q->count;
        } else {                              /* grow */
            int cap = q->capacity * 2;
            QueueEntry *grown = realloc(q->data, (size_t)cap * sizeof *grown);
            if (!grown) return FS_ERR_NO_SPACE;
            q->data = grown;
            q->capacity = cap;
        }
    }
    q->data[q->tail].node  = node;
    q->data[q->tail].depth = depth;
    q->tail++;
    q->count++;
    return FS_OK;
}

FSError queue_pop(Queue *q, QueueEntry *out)
{
    if (!q || !out) return FS_ERR_INVALID;
    if (q->count == 0) return FS_ERR_NOT_FOUND;
    *out = q->data[q->head];
    q->head++;
    q->count--;
    if (q->count == 0) q->head = q->tail = 0;
    return FS_OK;
}

int queue_is_empty(const Queue *q)
{
    return !q || q->count == 0;
}

int queue_size(const Queue *q)
{
    return q ? q->count : 0;
}
