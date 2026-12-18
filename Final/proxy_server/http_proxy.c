#define _GNU_SOURCE

#include "http_proxy.h"

#include <errno.h>
#include <netdb.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "common.h"

#define BUFFER_SIZE 8192  // max size of a client request's headers

/// @brief The parts of the client's request line the proxy needs.
struct http_request {
    char method[16];
    char host[256];
    char port[8];        // kept as a string for getaddrinfo
    char path[2048];
    char protocol[16];
    const char* rest;    // everything after the request line (headers + body)
    size_t rest_len;
};

static void handle_client_request(int client_socket);
static ssize_t receive_client_request(int client_socket, char* buffer, size_t size);
static bool parse_http_request(const char* buffer, size_t len, struct http_request* req);
static int connect_to_target_server(const char* host, const char* port);
static bool forward_request(int target_socket, const struct http_request* req);
static void forward_response(int target_socket, int client_socket);
static bool send_all(int fd, const char* data, size_t len);
static void send_error_response(int client_socket, int code, const char* reason, const char* detail);

/**
 * @brief The entry point to handle a client requests on a pthread.
 * @param arg heap-allocated client socket; freed here
 */
void handle_client_request_thread(void* arg) {
    int client_socket = *((int*)arg);
    free(arg);
    handle_client_request(client_socket);
    close(client_socket);  // closed on every path, success or failure
}

/**
 * @brief The main logic for handling a client request. Does not close
 * client_socket; the caller does.
 */
static void handle_client_request(int client_socket) {
    char buffer[BUFFER_SIZE];

    ssize_t len = receive_client_request(client_socket, buffer, sizeof(buffer));
    if (len <= 0) {
        return;
    }

    struct http_request req;
    if (!parse_http_request(buffer, (size_t)len, &req)) {
        send_error_response(client_socket, 400, "Bad Request",
                            "The proxy expects an absolute http:// URL.");
        return;
    }

    int target_socket = connect_to_target_server(req.host, req.port);
    if (target_socket < 0) {
        send_error_response(client_socket, 502, "Bad Gateway",
                            "The proxy could not connect to the target server.");
        return;
    }

    if (forward_request(target_socket, &req)) {
        forward_response(target_socket, client_socket);
        printf("Request completed: %s http://%s:%s%s\n", req.method, req.host, req.port, req.path);
    }

    close(target_socket);
}

/**
 * @brief Reads from the client until the end of the HTTP headers
 * ("\r\n\r\n"), EOF, or the buffer is full. A single recv() may return
 * only part of the request.
 * @return number of bytes read (buffer is NUL-terminated), or -1 on error
 */
static ssize_t receive_client_request(int client_socket, char* buffer, size_t size) {
    size_t total = 0;
    buffer[0] = '\0';

    while (total < size - 1) {
        ssize_t n = recv(client_socket, buffer + total, size - 1 - total, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            perror("Failed to receive data from client");
            return -1;
        }
        if (n == 0) {
            break;  // client closed its side
        }
        total += (size_t)n;
        buffer[total] = '\0';
        if (strstr(buffer, "\r\n\r\n") != NULL) {
            break;  // got the full header block
        }
    }

    if (total == 0) {
        fprintf(stderr, "Client sent no data\n");
        return -1;
    }
    return (ssize_t)total;
}

/**
 * @brief Parses the request line, e.g. "GET http://host:port/path HTTP/1.1",
 * into req. Only absolute http:// URLs are supported.
 */
static bool parse_http_request(const char* buffer, size_t len, struct http_request* req) {
    memset(req, 0, sizeof(*req));

    // Widths are one less than each buffer so sscanf can never overflow.
    char url[2048];
    if (sscanf(buffer, "%15s %2047s %15s", req->method, url, req->protocol) != 3) {
        fprintf(stderr, "Malformed request line\n");
        return false;
    }

    if (strncmp(url, "https://", 8) == 0) {
        fprintf(stderr, "Only HTTP requests are supported\n");
        return false;
    }
    if (strncmp(url, "http://", 7) != 0) {
        fprintf(stderr, "Unexpected URL '%s': proxy requires an absolute http:// URL\n", url);
        return false;
    }

    // Split "host[:port][/path]".
    const char* authority = url + 7;
    const char* path = strchr(authority, '/');
    size_t auth_len = path ? (size_t)(path - authority) : strlen(authority);

    const char* colon = memchr(authority, ':', auth_len);
    size_t host_len = colon ? (size_t)(colon - authority) : auth_len;
    if (host_len == 0 || host_len >= sizeof(req->host)) {
        fprintf(stderr, "Invalid host in URL '%s'\n", url);
        return false;
    }
    memcpy(req->host, authority, host_len);

    if (colon) {
        size_t port_len = auth_len - host_len - 1;
        if (port_len == 0 || port_len >= sizeof(req->port)) {
            fprintf(stderr, "Invalid port in URL '%s'\n", url);
            return false;
        }
        memcpy(req->port, colon + 1, port_len);
    } else {
        strcpy(req->port, "80");
    }

    snprintf(req->path, sizeof(req->path), "%s", path ? path : "/");

    // Headers (and any body bytes) follow the request line unchanged.
    const char* eol = strstr(buffer, "\r\n");
    if (eol) {
        req->rest = eol + 2;
        req->rest_len = len - (size_t)(req->rest - buffer);
    } else {
        req->rest = "\r\n";
        req->rest_len = 2;
    }

    printf("Parsed request: %s host=%s port=%s path=%s\n", req->method, req->host, req->port, req->path);
    return true;
}

/**
 * @brief Connects to the target server. Uses getaddrinfo, which (unlike
 * gethostbyname) is safe to call from multiple threads.
 * @return the connected socket, or -1 on failure
 */
static int connect_to_target_server(const char* host, const char* port) {
    struct addrinfo hints = {0};
    hints.ai_family = AF_UNSPEC;      // IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo* results;
    int rc = getaddrinfo(host, port, &hints, &results);
    if (rc != 0) {
        fprintf(stderr, "Cannot resolve '%s:%s': %s\n", host, port, gai_strerror(rc));
        return -1;
    }

    int sock = -1;
    for (struct addrinfo* ai = results; ai != NULL; ai = ai->ai_next) {
        sock = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (sock < 0) continue;
        if (connect(sock, ai->ai_addr, ai->ai_addrlen) == 0) break;
        close(sock);
        sock = -1;
    }
    freeaddrinfo(results);

    if (sock < 0) {
        fprintf(stderr, "Error connecting to target server %s:%s\n", host, port);
        return -1;
    }

    printf("Connected to target server %s:%s\n", host, port);
    return sock;
}

/**
 * @brief Sends the request to the target, rewriting the absolute URL in
 * the request line to just the path (origin servers expect "GET /path").
 */
static bool forward_request(int target_socket, const struct http_request* req) {
    char request_line[sizeof(req->method) + sizeof(req->path) + sizeof(req->protocol) + 8];
    int n = snprintf(request_line, sizeof(request_line), "%s %s %s\r\n",
                     req->method, req->path, req->protocol);

    if (!send_all(target_socket, request_line, (size_t)n) ||
        !send_all(target_socket, req->rest, req->rest_len)) {
        perror("Send to target server failed");
        return false;
    }
    return true;
}

/**
 * @brief Relays the target's response to the client until the target
 * closes the connection.
 */
static void forward_response(int target_socket, int client_socket) {
    char buffer[BUFFER_SIZE];
    ssize_t n;

    while ((n = recv(target_socket, buffer, sizeof(buffer), 0)) != 0) {
        if (n < 0) {
            if (errno == EINTR) continue;
            perror("Error receiving data from target server");
            return;
        }
        if (!send_all(client_socket, buffer, (size_t)n)) {
            perror("Error sending data to client");
            return;
        }
    }
}

/**
 * @brief Sends a minimal HTTP error response so the client sees why the
 * request failed (e.g. 502) instead of an empty reply.
 */
static void send_error_response(int client_socket, int code, const char* reason, const char* detail) {
    char body[256];
    int body_len = snprintf(body, sizeof(body), "%d %s\n%s\n", code, reason, detail);

    char response[512];
    int n = snprintf(response, sizeof(response),
                     "HTTP/1.1 %d %s\r\n"
                     "Content-Type: text/plain\r\n"
                     "Content-Length: %d\r\n"
                     "Connection: close\r\n"
                     "\r\n"
                     "%s",
                     code, reason, body_len, body);
    send_all(client_socket, response, (size_t)n);
}

/// @brief send() may write fewer bytes than asked; loop until all are sent.
static bool send_all(int fd, const char* data, size_t len) {
    while (len > 0) {
        ssize_t n = send(fd, data, len, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        data += n;
        len -= (size_t)n;
    }
    return true;
}
