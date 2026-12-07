#include <stdlib.h>
#include "queue.h"

void queue_init(Queue *q) {
    if (q == NULL)
        return;
    q->front = NULL;
    q->rear = NULL;
}

bool queue_is_empty(const Queue *q) {
    return q == NULL || q->front == NULL;
}

StatusCode queue_enqueue(Queue *q, Node *node) {
    if (q == NULL || node == NULL)
        return ERR_NULL_ARG;

    QueueNode *new_node = malloc(sizeof(QueueNode));
    if (new_node == NULL)
        return ERR_MEMORY;

    new_node->data = node;
    new_node->next = NULL;

    if (queue_is_empty(q)) {
        q->front = new_node;
        q->rear = new_node;
    } else {
        q->rear->next = new_node;
        q->rear = new_node;
    }
    return STATUS_OK;
}

StatusCode queue_dequeue(Queue *q, Node **result) {
    if (q == NULL || result == NULL)
        return ERR_NULL_ARG;

    *result = NULL;
    if (queue_is_empty(q))
        return ERR_NOT_FOUND;

    QueueNode *temp = q->front;
    *result = temp->data;
    q->front = q->front->next;
    if (q->front == NULL)
        q->rear = NULL;

    free(temp);
    return STATUS_OK;
}

void queue_clear(Queue *q) {
    if (q == NULL)
        return;
    while (!queue_is_empty(q)) {
        Node *removed = NULL;
        queue_dequeue(q, &removed);
    }
}