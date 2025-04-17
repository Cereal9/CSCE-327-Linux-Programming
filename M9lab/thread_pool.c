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
        pool->threads[i]->thread = pthread_create(pool->threads[i],NULL,do_work, params);
        pool->next_thread_id++;
    }

    return pool;
}

void thread_pool_destroy(struct thread_pool* pool) {

}