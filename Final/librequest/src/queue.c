#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "queue_internal.h"

queue_t* queue_init(pthread_mutex_t* mutex, pthread_cond_t* cond_var) {
    queue_t* que = malloc(sizeof(queue_t));
    if (!que) {
        handle_error("queue_init:malloc");
    }

    que->size = 0;
    que->mutex = mutex;
    que->cond_var = cond_var;
    que->isclosed = false;

    // Dummy header node: header->next is the first real element.
    que->header = calloc(1, sizeof(queue_node_t));
    if (!que->header) {
        handle_error("queue_init:calloc");
    }
    que->tail = que->header;

    return que;
}

void queue_enqueue(queue_t* que, void* data) {
    if (!que) {
        fprintf(stderr, "queue_enqueue: invalid queue\n");
        exit(EXIT_FAILURE);
    }
    if (!data) {
        fprintf(stderr, "queue_enqueue: NULL data\n");
        exit(EXIT_FAILURE);
    }

    queue_node_t* node = malloc(sizeof(queue_node_t));
    if (!node) {
        handle_error("queue_enqueue:malloc");
    }
    node->data = data;
    node->next = NULL;

    LOCK_MTX(que->mutex);
    que->tail->next = node;
    que->tail = node;
    que->size += 1;
    pthread_cond_signal(que->cond_var);  // wake one waiting worker
    UNLOCK_MTX(que->mutex);
}

void* queue_dequeue(queue_t* que) {
    if (que == NULL) return NULL;

    LOCK_MTX(que->mutex);

    // Block until there is work or the queue is closed.
    while (que->header->next == NULL && !que->isclosed) {
        pthread_cond_wait(que->cond_var, que->mutex);
    }

    queue_node_t* first = que->header->next;
    if (first == NULL) {
        // Closed and drained.
        UNLOCK_MTX(que->mutex);
        return NULL;
    }

    void* data = first->data;
    que->header->next = first->next;
    if (que->tail == first) {
        que->tail = que->header;
    }
    que->size -= 1;
    free(first);

    UNLOCK_MTX(que->mutex);
    return data;
}

void queue_close(queue_t* que) {
    LOCK_MTX(que->mutex);
    que->isclosed = true;
    pthread_cond_broadcast(que->cond_var);  // wake every waiting worker
    UNLOCK_MTX(que->mutex);
}

int queue_size(queue_t* que) {
    LOCK_MTX(que->mutex);
    int size = que->size;
    UNLOCK_MTX(que->mutex);
    return size;
}

bool queue_isclose(queue_t* que) {
    LOCK_MTX(que->mutex);
    bool closed = que->isclosed;
    UNLOCK_MTX(que->mutex);
    return closed;
}

void queue_destroy(queue_t* que) {
    if (!que) return;
    // Free any nodes still in the queue (their data belongs to the caller).
    queue_node_t* node = que->header;
    while (node) {
        queue_node_t* next = node->next;
        free(node);
        node = next;
    }
    free(que);
}
