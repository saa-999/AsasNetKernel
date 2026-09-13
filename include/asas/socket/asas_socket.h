#ifndef ASAS_SOCKET_H
#define ASAS_SOCKET_H

#include "asas/socket/socket.h"
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <errno.h>

#include "asas/socket/asas_connection.h"

typedef struct AsasSocket{
    int fd;
    char *port;
    
}AsasSocket_t;

#endif // ASAS_SOCKET_H