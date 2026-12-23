#include <stdlib.h>
#include "common.h"

#define QUEUE_START_CAPACITY 16

FSError queue_init(Queue *q) {
    if (q == NULL)
        return FS_ERR_INVALID;

    q->data = malloc(QUEUE_START_CAPACITY * sizeof(QueueEntry));
    q->head = 0;
    q->tail = 0;
    q->count = 0;
    q->capacity = 0;

    if (q->data == NULL)
        return FS_ERR_NO_SPACE;

    q->capacity = QUEUE_START_CAPACITY;
    return FS_OK;
}

void queue_free(Queue *q) {
    if (q == NULL)
        return;
    free(q->data);
    q->data = NULL;
    q->head = 0;
    q->tail = 0;
    q->count = 0;
    q->capacity = 0;
}

/* Private helper: double the array size when the queue is full. */
static FSError queue_grow(Queue *q) {
    int new_capacity = q->capacity * 2;
    QueueEntry *new_data = malloc((size_t)new_capacity * sizeof(QueueEntry));
    if (new_data == NULL)
        return FS_ERR_NO_SPACE;

    /* Copy the entries in order, starting at head, into the new array. */
    for (int i = 0; i < q->count; i++)
        new_data[i] = q->data[(q->head + i) % q->capacity];

    free(q->data);
    q->data = new_data;
    q->head = 0;
    q->tail = q->count;
    q->capacity = new_capacity;
    return FS_OK;
}

FSError queue_push(Queue *q, const Node *node, int depth) {
    if (q == NULL || node == NULL || q->data == NULL)
        return FS_ERR_INVALID;

    if (q->count == q->capacity) {
        FSError err = queue_grow(q);
        if (err != FS_OK)
            return err;
    }

    q->data[q->tail].node = node;
    q->data[q->tail].depth = depth;
    q->tail = (q->tail + 1) % q->capacity;
    q->count++;
    return FS_OK;
}

FSError queue_pop(Queue *q, QueueEntry *out) {
    if (q == NULL || out == NULL || q->data == NULL)
        return FS_ERR_INVALID;

    if (q->count == 0)
        return FS_ERR_NOT_FOUND;

    *out = q->data[q->head];
    q->head = (q->head + 1) % q->capacity;
    q->count--;
    return FS_OK;
}

int queue_is_empty(const Queue *q) {
    return q == NULL || q->count == 0;
}

int queue_size(const Queue *q) {
    if (q == NULL)
        return 0;
    return q->count;
}