#ifndef _NET_H
#define _NET_H

/**
 * @file net.h
 * @brief Network Interface Module for Asas Server.
 *
 * This header defines the structures, macros, and function prototypes required 
 * to establish a TCP/IP reverse proxy. It facilitates client connection handling, 
 * multiplexing via select(), and bridging traffic to a backend Django server.
 * * Key Features:
 * - IPv4/IPv6 Agnostic Initialization.
 * - Non-blocking I/O operations.
 * - Thread-safe logging mechanisms.
 */

// Enable POSIX extensions for getaddrinfo and strict standards
#define _POSIX_C_SOURCE 200809L

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/select.h>
#include <time.h>
#include <pthread.h> 
#include <netdb.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

// FIXED: Include http.h instead of redefining the struct to avoid conflicts
#ifdef HTTP_H
#error "http.h should be included before net.h to avoid redefinition conflicts."
#include "http.h" 
#else
#include "src/http/http.h"
#endif

/* --- Constants e& Configuration --- */

#define RECV_BUFFER_SIZE 8192
#define SEND_BUFFER_SIZE 8192
#define MAX_CLIENTS 1000      // Max concurrent connections allowed

/**
 * @brief Error handling macro.
 * * Checks a return value against an error condition. 
 * If the condition is met, it prints the system error message.
 * * @param opt   The return value to check.
 * @param msg   Context message for perror().
 * @param err   The error condition value (e.g., -1).
 * @param _exit If 1, terminate program; if 0, continue execution.
 */
#define HANDLE_ERROR(opt, msg, err, _exit) do { \
    if ((_exit) == 1) { \
        if ((opt) == (err)) { \
            perror((msg)); \
            exit(EXIT_FAILURE); \
        } \
    } else if ((_exit) == 0) { \
        if ((opt) == (err)) { \
            perror((msg)); \
            continue; \
        } \
    } \
} while(0)

/* --- Data Structures --- */

/**
 * @brief Configuration for the backend Django server.
 */
 struct BackendServerInfo {
    char *ip;       /**< Backend IP address (IPv4 string) */
    int port;       /**< Backend port number */
};

/**
 * @brief Session context for a connected client.
 * * Maintains the mapping between a client connection and its 
 * corresponding upstream connection to the Django backend.
 */
struct multi_client_info {
    int client_fd;  /**< File descriptor for the client socket */
    int django_fd;  /**< File descriptor for the backend socket */
    struct BackendServerInfo *backend_info; /**< Reference to backend config */
};

/* --- Function Prototypes --- */

/**
 * @brief Initializes and binds a TCP server socket.
 * * Uses getaddrinfo to handle both IPv4 and IPv6 addresses automatically.
 * Sets SO_REUSEADDR to allow immediate restart of the server.
 * * @param port The service port (as a string).
 * @param backlog Maximum length of the pending connections queue.
 * @return int Server socket file descriptor on success, -1 on failure.
 */
int init_server_socket(char *port, int backlog);

/**
 * @brief Sets a file descriptor to non-blocking mode.
 * * @param fd The socket file descriptor.
 * @return int 0 on success, -1 on failure.
 */
int set_socket_nonblocking(int fd);

/**
 * @brief Accepts an incoming connection request.
 * * @param socket_fd The listening server socket descriptor.
 * @return int New client socket descriptor on success, -1 on failure.
 */
int init_client_socket(int socket_fd);

/**
 * @brief Establishes a connection to the backend Django server.
 * * @param django_server Pointer to the backend configuration struct.
 * @return int Connected socket descriptor on success, -1 on failure.
 */
int handle_backend_connection(struct BackendServerInfo *backend_info);

/**
 * @brief formatting helper: Prints the IP address from a sockaddr structure.
 * * Supports both IPv4 and IPv6 address extraction.
 * * @param addr Pointer to the sockaddr_storage structure.
 */
void print_storage(struct sockaddr_storage *addr);

/**
 * @brief Debug helper: Prints Django server configuration.
 */
void print_django_info(struct BackendServerInfo *info);

/**
 * @brief Debug helper: Prints active session descriptors.
 */
void print_multi_client_info(struct multi_client_info *info);

/**
 * @brief Thread entry point for logging connections.
 * * Appends the client and backend file descriptors to 'client_logs.txt' 
 * with a timestamp. Handles memory cleanup for the passed argument.
 * * @param arg Pointer to a heap-allocated multi_client_info struct.
 * @return void* Always returns NULL.
 */
void *logs_client_file(void *arg);

/**
 * @brief Main event loop using I/O Multiplexing.
 * * Monitors the client SSL and Django socket for data.
 * * Bridges traffic between them (Client <-> Proxy <-> Django).
 * * @param ssl The SSL structure for the client.
 * @param django_fd The file descriptor for the backend.
 */
void manage_multiple_clients(SSL *ssl, int django_fd);

/**
 * @brief Resource cleanup helper.
 * * Closes associated sockets and frees the info structure.
 * * @param info Pointer to the session structure to free.
 */
void free_multi_client_info(struct multi_client_info *info);

#endif /* _NET_H */