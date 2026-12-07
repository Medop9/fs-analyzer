#ifndef QUEUE_H
#define QUEUE_H

#include "common.h"

typedef struct QueueNode {
    Node *data;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front;
    QueueNode *rear;
} Queue;

/* Queue functions */
void queue_init(Queue *q);
bool queue_is_empty(const Queue *q);
StatusCode queue_enqueue(Queue *q, Node *node);
StatusCode queue_dequeue(Queue *q, Node **result);
void queue_clear(Queue *q);

#endif