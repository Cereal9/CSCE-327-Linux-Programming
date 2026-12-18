#define _GNU_SOURCE

#include "thread_pool.h"

#include <pthread.h>

#include "common.h"
#include "worker_thread.h"

/// @brief The pool's private layout; callers only see thread_pool_t*.
struct thread_pool {
    int num_threads;     // number of workers started
    pthread_t* threads;  // one handle per worker, for pthread_join
};

static void create_worker_thread(pthread_t* thread, struct worker_thread_params* params) {
    // Threads are joinable by default, so no attributes are needed.
    int rval = pthread_create(thread, NULL, do_work, params);
    if (rval != 0) {
        // pthread_create returns the error code; it does not set errno.
        handle_error_en(rval, "pthread_create create worker thread");
    }
}

thread_pool_t* thread_pool_init(queue_t* que, int num_threads) {
    if (num_threads < 1 || num_threads > MAX_WORKER_THREADS) {
        fprintf(stderr, "thread_pool_init: num_threads must be 1..%d (got %d)\n",
                MAX_WORKER_THREADS, num_threads);
        return NULL;
    }

    thread_pool_t* pool = malloc(sizeof(*pool));
    if (!pool) {
        handle_error("thread_pool_init:malloc");
    }
    pool->num_threads = num_threads;
    pool->threads = calloc((size_t)num_threads, sizeof(pthread_t));
    if (!pool->threads) {
        handle_error("thread_pool_init:calloc");
    }

    for (int i = 0; i < num_threads; i++) {
        // Each worker owns and frees its params (see do_work).
        struct worker_thread_params* params = malloc(sizeof(*params));
        if (!params) {
            handle_error("thread_pool_init:malloc");
        }
        params->que = que;
        params->thread_id = i + 1;
        create_worker_thread(&pool->threads[i], params);
    }

    return pool;
}

void thread_pool_destroy(thread_pool_t* pool) {
    if (!pool) return;
    for (int i = 0; i < pool->num_threads; i++) {
        pthread_join(pool->threads[i], NULL);
    }
    free(pool->threads);
    free(pool);
}
