#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <string.h>
#include <stdlib.h>

#include "net/socket.h"
#include "mem.h"

/**
 * Foundation Networking Engine version v0.0.1
 */
#define PORT "8080"
#define BACKLOG 1000

socket_t asas_socket_create_and_bind() {
    struct addrinfo hints, *res, *p;
    socket_t sock;
    int yes = 1;

    sock.socket_fd = -1;
    sock.listen_fd = -1;
    sock.addrs = NULL;
    sock.addr_len = 0;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(NULL, PORT, &hints, &res) != 0) {
        perror("[!] getaddrinfo error");
        return sock;
    }

    for (p = res; p != NULL; p = p->ai_next) {
        sock.socket_fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sock.socket_fd < 0) {
            continue;
        }

        if (setsockopt(sock.socket_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1) {
            perror("setsockopt");
            close(sock.socket_fd);
            freeaddrinfo(res);
            sock.socket_fd = -1;
            return sock;
        }

        if (bind(sock.socket_fd, p->ai_addr, p->ai_addrlen) == 0) {
            break;
        }

        close(sock.socket_fd);
    }

    freeaddrinfo(res);

    if (p == NULL) {
        fprintf(stderr, "[!] Failed to bind socket\n");
        sock.socket_fd = -1;
        return sock;
    }

    return sock;
}

socket_t asas_socket_listen_and_accept(socket_t server_info) {
    AsasMeme_t *pool = asmem(ASAS_MAX_ALLOC_FROM_POOL);
    if (!pool) {
        perror("[!] FAILED to create memory pool");
        server_info.listen_fd = -1;
        return server_info;
    }

    server_info.addrs = (struct sockaddr_storage *)asmem_alloc(pool, sizeof(struct sockaddr_storage));
    if (!server_info.addrs) {
        perror("[!] FAILED to allocate address storage");
        server_info.listen_fd = -1;
        return server_info;
    }
    
    server_info.addr_len = sizeof(struct sockaddr_storage);

    if (listen(server_info.socket_fd, BACKLOG) == -1) {
        perror("[!] FAILED Listen");
        server_info.listen_fd = -1;
        return server_info;
    }

    server_info.listen_fd = accept(server_info.socket_fd, 
                                   (struct sockaddr *)server_info.addrs, 
                                   &server_info.addr_len);
    
    if (server_info.listen_fd < 0) {
        perror("[!] FAILED accept");
        server_info.listen_fd = -1;
    }

    return server_info;
}
