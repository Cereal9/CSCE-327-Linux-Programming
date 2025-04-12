#include "thread_pool.h"

#include "common.h"

struct thread_pool* thread_pool_init(queue_t* que, int num_threads) {
    //Allocate memory for thread pool
    struct thread_pool* pool = malloc(sizeof(struct thread_pool));
    if (!pool){
        perror("thread_pool:malloc");
        exit(EXIT_FAILURE);
    }
    pool->num_threads = num_threads;
    pool->next_thread_id = 0;
    pool->que = que;
    for (int i = 0; i < num_threads; i++) {
        pool->threads[i].thread_id = pool->next_thread_id++;
        int result = pthread_create(&pool->threads[i].thread, NULL, do_work, pool); //might not need pool argument
    }

    return pool;
}

void thread_pool_destroy(struct thread_pool* pool) {
    if (!pool) return;

    // Signal the queue to close so that worker threads can exit
    queue_close(pool->que);  // You must implement this function in queue.c

    // Wait for all threads to exit
    for (int i = 0; i < pool->num_threads; ++i) {
        pthread_join(pool->threads[i].thread, NULL);
    }

    free(pool);
}