/**
 * @file socket.h
 * @brief Socket initialization and connection handling.
 */

#ifndef ASAS_SOCKET_H
#define ASAS_SOCKET_H

#include <sys/socket.h>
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

/**
 * @brief Listens and accepts a connection.
 */
socket_t socket_accept(socket_t server_info);

#endif /* ASAS_SOCKET_H */

