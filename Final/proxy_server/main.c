#define _GNU_SOURCE

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <signal.h>

#include "common.h"
#include "http_proxy.h"
#include "queue.h"
#include "thread_pool.h"

#define LISTEN_PORT 8080  // Proxy listens on this port

volatile sig_atomic_t keep_running = 1;
int socket_fd;
pthread_cond_t req_cond;

void handle_sigint(int sig) {
    keep_running = 0;
    pthread_cond_broadcast(&req_cond);  // Wake up all waiting threads
    close(socket_fd);  // Close the server socket
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <num_threads>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int num_threads = atoi(argv[1]);
    if (num_threads <= 0) {
        fprintf(stderr, "Invalid number of threads: %d\n", num_threads);
        exit(EXIT_FAILURE);
    }

    // Initialize queue and thread pool
    pthread_mutex_t req_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t req_cond;
    pthread_condattr_t cvattr;
    pthread_condattr_init(&cvattr);
    pthread_cond_init(&req_cond, &cvattr);

    queue_t* que = queue_init(&req_mutex, &req_cond);
    struct thread_pool* thread_pool = thread_pool_init(que, num_threads);

    // Create socket
    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(LISTEN_PORT);

    if (bind(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("ERROR on binding");
        exit(EXIT_FAILURE);
    }

    if (listen(socket_fd, 5) < 0) {
        perror("ERROR on listen");
        exit(EXIT_FAILURE);
    }

    fprintf(stderr, "Server is running on port %d with %d threads.\n", LISTEN_PORT, num_threads);

    signal(SIGINT, handle_sigint);

    while (keep_running) {
        int* client_socket = malloc(sizeof(int));
        if (client_socket == NULL) {
            perror("Failed to allocate memory for client socket");
            continue;
        }

        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        *client_socket = accept(socket_fd, (struct sockaddr*)&client_addr, &client_len);
        if (*client_socket < 0) {
            perror("ERROR on accept");
            free(client_socket);
            continue;
        }

        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(client_addr.sin_addr), ip_str, sizeof(ip_str));
        fprintf(stderr, "Accepted connection from %s:%d\n", ip_str, ntohs(client_addr.sin_port));

        request_t* request = malloc(sizeof(request_t));
        if (request == NULL) {
            perror("Failed to allocate memory for request");
            close(*client_socket);
            free(client_socket);
            continue;
        }

        request->arg = client_socket;
        request->work_fn = handle_client_request_thread;

        queue_enqueue(que, request);
    }

    // Cleanup
    pthread_condattr_destroy(&cvattr);
    pthread_cond_destroy(&req_cond);
    queue_close(que);
    queue_destroy(que);
    close(socket_fd);

    return EXIT_SUCCESS;
}