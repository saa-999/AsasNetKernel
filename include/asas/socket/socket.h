/**
 * @file socket.h
 * @brief Socket initialization and connection handling.
 */

#ifndef ASAS_SOCKET_H
#define ASAS_SOCKET_H

#include "asas/socket/socket.h"
#include <netinet/in.h>

typedef struct {
    int socket_fd;
    int listen_fd;
    struct sockaddr_storage *addrs;
    socklen_t addr_len;
} socket_t;

/**
 * @brief Creates and binds a socket.
 */
socket_t socket_init();

#endif /* ASAS_SOCKET_H */
