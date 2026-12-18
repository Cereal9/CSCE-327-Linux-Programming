/**
 * Public interface for the worker thread pool.
 *
 * The pool is opaque: callers get a thread_pool_t* handle and can only
 * create and destroy it. How the workers are stored and started lives in
 * src/thread_pool.c, so it can change without touching any caller.
 */
#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include "queue.h"

/// @brief Largest pool thread_pool_init accepts.
#define MAX_WORKER_THREADS 20

/// @brief A pool of worker threads that run requests pulled from a queue.
typedef struct thread_pool thread_pool_t;

/// @brief Starts num_threads workers that dequeue request_t items from que
/// and run them, until the queue is closed and drained.
/// @param que the queue the workers pull requests from
/// @param num_threads number of workers, 1..MAX_WORKER_THREADS
/// @return the pool, or NULL if num_threads is out of range
extern thread_pool_t* thread_pool_init(queue_t* que, int num_threads);

/// @brief Waits for every worker to exit, then frees the pool.
/// Call queue_close() first, or this waits forever.
/// @param pool the pool (NULL is ignored)
extern void thread_pool_destroy(thread_pool_t* pool);

#endif
