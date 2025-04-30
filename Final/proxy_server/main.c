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

void handle_sigint(int sig) {
    keep_running = 0;
}


int main(int argc, char* argv[]) {
    // Accept command-line arguments for the number of threads
    int num_threads = atoi(argv[1]);
    
    int num_threads = 2;    // provide a default number of threads
    if (argc == 2) {
        num_threads = atoi(argv[1]);
    }






    // TODO Initialize a queue and thread pool to handle requests
    int ret = 0;
    pthread_mutex_t req_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t req_cond;
    pthread_attr_t attr;
    pthread_condattr_t cvattr;
    pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);

	if ((ret = pthread_condattr_init(&cvattr)))
		perror("pthread_condattr_init failed.\n");
	if ((ret = pthread_cond_init(&req_cond, &cvattr)))
		perror("pthread_cond_init failed.\n");

    queue_t* que =  queue_init(&req_mutex, &req_cond);
    struct thread_pool* thread_pool = thread_pool_init(que, num_threads);





    // TODO Create socket for the proxy server to listen on the LISTEN_PORT
    int socket_fd, newsocket_fd, portno;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[256];

    socket_fd = socket(AF_INET, SOCK_STREAM, 0);

    if(socket_fd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) != 0) {
        perror("ERROR setting socket options");
        exit(EXIT_FAILURE);
    }


    memset((char *)&server_addr, 0, sizeof(server_addr));
    portno = LISTEN_PORT;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(portno);


    if (bind(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("ERROR on binding");
        exit(EXIT_FAILURE);
    }


    if (listen(socket_fd, 5) < 0) {
        perror("ERROR on listen");
        exit(EXIT_FAILURE);
    }

    client_len = sizeof(client_addr);
    newsocket_fd = accept(socket_fd, (struct sockaddr*)&client_addr, &client_len);

    if (newsocket_fd < 0) {
        perror("ERROR on accept");
        exit(EXIT_FAILURE);
    }
    
    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(client_addr.sin_addr), ip_str, sizeof(ip_str));

    fprintf(stderr, "Accepted connection from %s:%d\n", ip_str, ntohs(client_addr.sin_port));
    



    
    // TODO Add a signal handler to cleanly shutdown the server
    // when a SIGINT (ctrl-c) is received.
    signal(SIGINT, handle_sigint);

    // TODO Accept incoming client connections. Add a request_t to the queue to
    // handle the client's HTTP request. The client socket is the argument to be
    // passed to the handle_client_request_thread function.
    // Continue to accept client connections until SIGINT is received.
    while (keep_running) {
        // Allocate memory for the client socket
        int* client_socket = malloc(sizeof(int));
        if (client_socket == NULL) {
            perror("Failed to allocate memory for client socket");
        }

        // Accept a new client connection
        *client_socket = accept(socket_fd, (struct sockaddr*)&client_addr, &client_len);
        if (*client_socket < 0) {
            perror("ERROR on accept");
            free(client_socket);  // Free allocated memory
        }

        // Log the accepted connection
        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(client_addr.sin_addr), ip_str, sizeof(ip_str));
        fprintf(stderr, "Accepted connection from %s:%d\n", ip_str, ntohs(client_addr.sin_port));

        // Create a new request_t object
        request_t* request = malloc(sizeof(request_t));
        if (request == NULL) {
            perror("Failed to allocate memory for request");
            close(*client_socket);  // Close the client socket
            free(client_socket);    // Free allocated memory
        }

        // Populate the request object
        request->arg = client_socket;
        request->work_fn = handle_client_request_thread;

        // Enqueue the request into the queue
        queue_enqueue(que, request);  // No return value to check

    }

    // TODO perform any clean up before server 
    pthread_condattr_destroy(&cvattr);
    pthread_attr_destroy(&attr);
    queue_close(que);
    thread_pool_destroy(thread_pool);
    queue_destroy(que);
    pthread_exit((void*)0);
    return EXIT_SUCCESS;
}