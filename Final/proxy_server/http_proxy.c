#define _GNU_SOURCE

#include "http_proxy.h"

#include <errno.h>
#include <netdb.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "common.h"
#include "proc_status.h"

#define BUFFER_SIZE 8192              // relay buffer for the target's response
#define INITIAL_REQUEST_SIZE 1024     // request buffer starts here and doubles
#define MAX_REQUEST_SIZE (64 * 1024)  // header block larger than this gets 431
#define STATUS_PATH "/proxy-status"   // served by the proxy itself, not forwarded

// How long one recv/send/connect may block before the proxy gives up. Without
// this, a client or target that goes quiet pins a worker thread forever, and
// shutdown (which joins every worker) never finishes.
#define IO_TIMEOUT_SECONDS 10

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
static char* receive_client_request(int client_socket, size_t* out_len, int* http_error);
static bool is_status_request(const char* buffer);
static void send_status_page(int client_socket);
static bool parse_http_request(const char* buffer, size_t len, struct http_request* req);
static bool set_socket_timeouts(int fd);
static bool is_timeout(int err);
static int connect_to_target_server(const char* host, const char* port, bool* timed_out);
static bool forward_request(int target_socket, const struct http_request* req);
static bool forward_response(int target_socket, int client_socket);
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
    if (!set_socket_timeouts(client_socket)) {
        return;
    }

    size_t len;
    int http_error = 0;
    char* buffer = receive_client_request(client_socket, &len, &http_error);
    if (buffer == NULL) {
        if (http_error == 431) {
            send_error_response(client_socket, 431, "Request Header Fields Too Large",
                                "The request headers exceed the proxy's limit.");
        } else if (http_error == 408) {
            send_error_response(client_socket, 408, "Request Timeout",
                                "The client did not finish sending its request in time.");
        }
        return;
    }

    if (is_status_request(buffer)) {
        send_status_page(client_socket);
        free(buffer);
        return;
    }

    struct http_request req;
    if (!parse_http_request(buffer, len, &req)) {
        send_error_response(client_socket, 400, "Bad Request",
                            "The proxy expects an absolute http:// URL.");
        free(buffer);
        return;
    }

    bool timed_out = false;
    int target_socket = connect_to_target_server(req.host, req.port, &timed_out);
    if (target_socket < 0) {
        if (timed_out) {
            send_error_response(client_socket, 504, "Gateway Timeout",
                                "The target server did not accept the connection in time.");
        } else {
            send_error_response(client_socket, 502, "Bad Gateway",
                                "The proxy could not connect to the target server.");
        }
        free(buffer);
        return;
    }

    if (forward_request(target_socket, &req) &&
        forward_response(target_socket, client_socket)) {
        printf("Request completed: %s http://%s:%s%s\n", req.method, req.host, req.port, req.path);
    }

    close(target_socket);
    free(buffer);  // req.rest points into buffer, so free it last
}

/**
 * @brief Reads from the client until the end of the HTTP headers
 * ("\r\n\r\n") or EOF. A single recv() may return only part of the
 * request.
 *
 * The buffer starts small and doubles with realloc(3) as needed, up to
 * MAX_REQUEST_SIZE (ch 4: realloc may move the block, so the result goes
 * into a temporary; assigning it straight to buffer would leak the old
 * block if realloc failed).
 *
 * @param out_len set to the number of bytes read
 * @param http_error set to 431 when the headers exceed MAX_REQUEST_SIZE,
 * or 408 when the client goes quiet for IO_TIMEOUT_SECONDS
 * @return a malloc'd, NUL-terminated buffer the caller frees, or NULL
 */
static char* receive_client_request(int client_socket, size_t* out_len, int* http_error) {
    size_t cap = INITIAL_REQUEST_SIZE;
    size_t total = 0;
    char* buffer = malloc(cap);
    if (buffer == NULL) {
        perror("malloc request buffer");
        return NULL;
    }
    buffer[0] = '\0';

    for (;;) {
        if (total == cap - 1) {  // full: room only for the NUL
            if (cap >= MAX_REQUEST_SIZE) {
                fprintf(stderr, "Request headers exceed %d bytes\n", MAX_REQUEST_SIZE);
                *http_error = 431;
                free(buffer);
                return NULL;
            }
            char* bigger = realloc(buffer, cap * 2);
            if (bigger == NULL) {
                perror("realloc request buffer");
                free(buffer);
                return NULL;
            }
            buffer = bigger;
            cap *= 2;
        }

        ssize_t n = recv(client_socket, buffer + total, cap - 1 - total, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            if (is_timeout(errno)) {
                fprintf(stderr, "Client sent nothing for %d s; giving up\n", IO_TIMEOUT_SECONDS);
                *http_error = 408;
                free(buffer);
                return NULL;
            }
            perror("Failed to receive data from client");
            free(buffer);
            return NULL;
        }
        if (n == 0) {
            break;  // client closed its side
        }

        // Only the new bytes (plus 3 before them, in case "\r\n\r\n" was
        // split across two reads) need searching.
        size_t search_from = total >= 3 ? total - 3 : 0;
        total += (size_t)n;
        buffer[total] = '\0';
        if (strstr(buffer + search_from, "\r\n\r\n") != NULL) {
            break;  // got the full header block
        }
    }

    if (total == 0) {
        fprintf(stderr, "Client sent no data\n");
        free(buffer);
        return NULL;
    }
    *out_len = total;
    return buffer;
}

/// @brief True for "GET /proxy-status", sent straight to the proxy (an
/// origin-form URL) rather than through it (an absolute http:// URL).
static bool is_status_request(const char* buffer) {
    const char prefix[] = "GET " STATUS_PATH;
    size_t n = sizeof(prefix) - 1;
    return strncmp(buffer, prefix, n) == 0 && (buffer[n] == ' ' || buffer[n] == '?');
}

/// @brief Serves the proxy's own status page (see proc_status.c).
static void send_status_page(int client_socket) {
    size_t body_len;
    char* body = build_status_page(&body_len);
    if (body == NULL) {
        send_error_response(client_socket, 500, "Internal Server Error",
                            "Could not build the status page.");
        return;
    }

    char header[256];
    int n = snprintf(header, sizeof(header),
                     "HTTP/1.1 200 OK\r\n"
                     "Content-Type: text/plain; charset=utf-8\r\n"
                     "Content-Length: %zu\r\n"
                     "Connection: close\r\n"
                     "\r\n",
                     body_len);
    if (send_all(client_socket, header, (size_t)n)) {
        send_all(client_socket, body, body_len);
    }
    free(body);
    printf("Served %s\n", STATUS_PATH);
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
 * @param timed_out set to true if a connect attempt timed out (504, not 502)
 * @return the connected socket, or -1 on failure
 */
static int connect_to_target_server(const char* host, const char* port, bool* timed_out) {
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
        // Set before connect(): on Linux SO_SNDTIMEO also bounds connect(),
        // which then fails with EINPROGRESS (see socket(7)).
        if (set_socket_timeouts(sock) && connect(sock, ai->ai_addr, ai->ai_addrlen) == 0) break;
        if (is_timeout(errno)) {
            *timed_out = true;
        }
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
 * closes the connection. If the target goes quiet before sending
 * anything, the client gets a 504; once part of the response has been
 * relayed, a status line can't be sent any more, so the connection is
 * just closed.
 * @return true if the whole response was relayed
 */
static bool forward_response(int target_socket, int client_socket) {
    char buffer[BUFFER_SIZE];
    size_t relayed = 0;
    ssize_t n;

    while ((n = recv(target_socket, buffer, sizeof(buffer), 0)) != 0) {
        if (n < 0) {
            if (errno == EINTR) continue;
            if (is_timeout(errno)) {
                fprintf(stderr, "Target server silent for %d s; giving up\n", IO_TIMEOUT_SECONDS);
                if (relayed == 0) {
                    send_error_response(client_socket, 504, "Gateway Timeout",
                                        "The target server did not respond in time.");
                }
                return false;
            }
            perror("Error receiving data from target server");
            return false;
        }
        if (!send_all(client_socket, buffer, (size_t)n)) {
            perror("Error sending data to client");
            return false;
        }
        relayed += (size_t)n;
    }
    return true;
}

/**
 * @brief Bounds every blocking recv/send/connect on fd to
 * IO_TIMEOUT_SECONDS. A timed-out call fails with EAGAIN/EWOULDBLOCK
 * (EINPROGRESS for connect) instead of blocking forever.
 */
static bool set_socket_timeouts(int fd) {
    struct timeval tv = {.tv_sec = IO_TIMEOUT_SECONDS, .tv_usec = 0};
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0 ||
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) < 0) {
        perror("setsockopt timeout");
        return false;
    }
    return true;
}

/// @brief True if err is what a socket call sets when its timeout expires.
static bool is_timeout(int err) {
    return err == EAGAIN || err == EWOULDBLOCK || err == EINPROGRESS;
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
