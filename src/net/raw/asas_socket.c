#include "asas/net/Raw/asas_socket.h"

#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

asas_kerror_t asas_socket_open(asas_raw_socket_t *sock, int protocol)
{
    if (sock == NULL)
        return ASAS_ERR_INVALID_ARGS;

    sock->fd = -1;

    if (protocol < 0 || protocol > 255)
        return ASAS_ERR_INVALID_ARGS;

    int fd = socket(AF_INET, SOCK_RAW, protocol);
    if (fd < 0) {
        if (errno == EPERM || errno == EACCES)
            return ASAS_ERR_NO_PERMISSION;
        return ASAS_ERR_SOCKET;
    }

    int on = 1;
    if (setsockopt(fd, IPPROTO_IP, IP_HDRINCL, &on, sizeof(on)) < 0) {
        close(fd);
        return ASAS_ERR_SOCKET;
    }

    sock->fd       = fd;
    sock->protocol = (uint8_t)protocol;
    sock->kind     = (protocol == IPPROTO_RAW)
                         ? ASAS_SOCKET_SEND_ONLY
                         : ASAS_SOCKET_SEND_RECV;
    return ASAS_OK;
}

void asas_socket_close(asas_raw_socket_t *sock)
{
    if (sock == NULL || sock->fd < 0)
        return;

    close(sock->fd);
    sock->fd = -1;
}
