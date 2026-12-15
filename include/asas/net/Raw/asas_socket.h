#ifndef ASAS_SOCKET_H
#define ASAS_SOCKET_H

#include <stdint.h>
#include "asas/kerror.h"

typedef enum {
    ASAS_SOCKET_SEND_RECV = 0,  /* can send and receive */
    ASAS_SOCKET_SEND_ONLY = 1   /* opened with 255, can only send */
} asas_socket_kind_t;

typedef struct {
    int                fd;        
    uint8_t            protocol;
    asas_socket_kind_t kind;
} asas_raw_socket_t;

/*
 * Open a raw IPv4 socket. The caller writes the IP header.
 * protocol must be 0-255.
 * 255 (IPPROTO_RAW) opens a send-only socket.
 */
asas_kerror_t asas_socket_open(asas_raw_socket_t *sock, int protocol);


void asas_socket_close(asas_raw_socket_t *sock);

#endif /* ASAS_SOCKET_H */
