#include "worker_thread.h"

#include "common.h"

void* do_work(void* worker_thread_params) {
    struct worker_thread_params* params = (struct worker_thread_params*)worker_thread_params;
    fprintf(stderr, "thread-%d starting\n", params->thread_id);

    int req_count = 0;
    request_t* req;

    // queue_dequeue blocks until work arrives; NULL means closed and drained.
    while ((req = queue_dequeue(params->que)) != NULL) {
        req->work_fn(req->arg);
        req_count++;
        free(req);
    }

    fprintf(stderr, "thread-%d exiting. Processed %d requests.\n", params->thread_id, req_count);

    free(params);
    return NULL;
}
