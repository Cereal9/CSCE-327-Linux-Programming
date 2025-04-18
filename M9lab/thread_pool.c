#define _GNU_SOURCE

#include "thread_pool.h"
#include "common.h"

struct thread_pool* thread_pool_init(queue_t* que, int num_threads) {
    struct thread_pool* pool = malloc(sizeof(struct thread_pool));
    if (!pool) {
        handle_error("thread_pool_init:malloc");
    }
    pool->next_thread_id = 1;
    pool->num_threads = num_threads;

    for (int i=0; i < num_threads; i++) {
        struct worker_thread_params* params = malloc(sizeof(struct worker_thread_params));
        params->que = que;
        params->thread_id = pool->next_thread_id;
        pool->threads[i] = malloc(sizeof(struct worker_thread));
        pool->threads[i]->thread_id = pool->next_thread_id; 
        create_worker_thread(&pool->threads[i]->thread, params);
        pool->next_thread_id++;
    }

    return pool;
}

void create_worker_thread(pthread_t* thread, struct worker_thread_params* params) {
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);
    int rval = 0;
    if ((rval = pthread_create(thread, &attr, do_work, params)) != 0) {
        handle_error("pthread_create create worker thread");
    }
    pthread_attr_destroy(&attr);
}


void thread_pool_destroy(struct thread_pool* pool) {
    if (!pool) return;
    // Wait for all threads to finish
    for (int i = 0; i < pool->num_threads; i++) {
        pthread_join(pool->threads[i]->thread, NULL);
        free(pool->threads[i]); // Free each worker_thread structure
    }
    // Free the thread pool structure
    free(pool);
}