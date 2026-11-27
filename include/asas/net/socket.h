#ifndef ASAS_NET_SOCKET_H
#define ASAS_NET_SOCKET_H

#include "asas/platform.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TCP    0x001
#define UDP    0x002
#define IPV4   0x004
#define IPV6   0x008
#define IPANY  0x010

typedef  struct port{
  const char* port;
  uint32_t flags;
  struct port *next;
}port_t;



typedef struct ip_config{
  char* ip;
  uint8_t flags; 
}ip_config_t;

typedef struct config{

  port_t *port ;
  struct ip_config *ip;
  uint8_t flags ; // protocols 
}config_t;

typedef struct socket{
  asas_epoll_fd_t fd ;
  uint8_t flags;
  uint8_t kind;
  struct socket *next;
}socket_t;


 
socket_t* init_socket(config_t *config);

#ifdef __cplusplus
}
#endif

#endif /* ASAS_NET_SOCKET_H */
