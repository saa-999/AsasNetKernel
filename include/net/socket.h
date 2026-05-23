#ifndef ASAS_SOCKET_H
#define ASAS_SOCKET_H

#include <sys/socket.h>
#include <netinet/in.h>

/*
 * @File to establish connection and listen
 */
typedef struct {
    int socket_fd;                  /* Server listening socket */
    int listen_fd;                  /* Accepted client socket */
    struct sockaddr_storage *addrs; /* Pointer to client address storage */
    socklen_t addr_len;             /* Length of the address */
} socket_t;

/**
 * Creates a socket and binds it to the configured PORT.
 * @return socket_t with socket_fd set on success, or -1 on failure.
 */
socket_t asas_socket_create_and_bind();

/**
 * Starts listening on the socket and blocks to accept a single connection.
 * @param server_info The socket structure containing an active socket_fd.
 * @return socket_t with listen_fd set on success, or -1 on failure.
 */
socket_t asas_socket_listen_and_accept(socket_t server_info);

#endif /* ASAS_SOCKET_H */
