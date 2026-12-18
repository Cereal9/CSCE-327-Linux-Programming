#define _GNU_SOURCE

#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "common.h"
#include "http_proxy.h"
#include "proc_status.h"
#include "queue.h"
#include "thread_pool.h"

#define LISTEN_PORT 8080  // Proxy listens on this port

static volatile sig_atomic_t keep_running = 1;

// Only async-signal-safe work here: set the flag. accept() then fails with
// EINTR (no SA_RESTART) and the main loop shuts everything down.
static void handle_shutdown(int sig) {
    (void)sig;
    keep_running = 0;
}

static int create_listen_socket(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        handle_error("socket");
    }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        handle_error("bind");
    }
    if (listen(fd, SOMAXCONN) < 0) {
        handle_error("listen");
    }
    return fd;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <num_threads 1-%d>\n", argv[0], MAX_WORKER_THREADS);
        exit(EXIT_FAILURE);
    }

    char* end;
    long num_threads = strtol(argv[1], &end, 10);
    if (*end != '\0' || num_threads < 1 || num_threads > MAX_WORKER_THREADS) {
        fprintf(stderr, "Invalid number of threads '%s' (must be 1-%d)\n",
                argv[1], MAX_WORKER_THREADS);
        exit(EXIT_FAILURE);
    }

    // ch 3: make sure we can open enough descriptors and dump core on a crash.
    setup_resource_limits((int)num_threads);

    // Block SIGINT/SIGTERM before creating workers so they inherit the mask
    // and the signal is always delivered to the main (accepting) thread.
    sigset_t shutdown_sigs, old_mask;
    sigemptyset(&shutdown_sigs);
    sigaddset(&shutdown_sigs, SIGINT);
    sigaddset(&shutdown_sigs, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &shutdown_sigs, &old_mask);

    pthread_mutex_t req_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t req_cond = PTHREAD_COND_INITIALIZER;

    queue_t* que = queue_init(&req_mutex, &req_cond);
    thread_pool_t* pool = thread_pool_init(que, (int)num_threads);
    if (pool == NULL) {
        exit(EXIT_FAILURE);
    }

    int listen_fd = create_listen_socket(LISTEN_PORT);

    struct sigaction sa = {0};
    sa.sa_handler = handle_shutdown;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;  // no SA_RESTART: let accept() return EINTR
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    pthread_sigmask(SIG_SETMASK, &old_mask, NULL);

    fprintf(stderr, "Server is running on port %d with %ld threads.\n", LISTEN_PORT, num_threads);
    fprintf(stderr, "Status page: curl http://localhost:%d/proxy-status\n", LISTEN_PORT);

    while (keep_running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(listen_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            if (errno != EINTR) {
                perror("accept");
            }
            continue;  // loop condition re-checks keep_running
        }

        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, ip_str, sizeof(ip_str));
        fprintf(stderr, "Accepted connection from %s:%d\n", ip_str, ntohs(client_addr.sin_port));

        int* client_socket = malloc(sizeof(int));
        request_t* request = malloc(sizeof(request_t));
        if (client_socket == NULL || request == NULL) {
            perror("malloc");
            free(client_socket);
            free(request);
            close(client_fd);
            continue;
        }

        *client_socket = client_fd;
        request->arg = client_socket;
        request->work_fn = handle_client_request_thread;
        queue_enqueue(que, request);
    }

    // Shutdown: stop accepting, let workers drain the queue, then clean up.
    fprintf(stderr, "\nShutting down...\n");
    close(listen_fd);
    queue_close(que);           // wakes all workers; they exit once the queue is empty
    thread_pool_destroy(pool);  // joins every worker
    queue_destroy(que);
    pthread_cond_destroy(&req_cond);
    pthread_mutex_destroy(&req_mutex);

    return EXIT_SUCCESS;
}
