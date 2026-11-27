#include "asas/net/socket.h"
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <fcntl.h>
#include "asas/platform.h"
#include "asas/compiler.h"
#include  "asas/kerror.h"
#include <stdlib.h>
#include <stddef.h>

static uint8_t non_blocking(asas_epoll_fd_t fd){
  int flags = fcntl(fd , F_GETFL , 0);
  if(flags < 0) ASAS_SET_ERR_AND_RETURN(ASAS_ERR_BLOCKING_FAIL , "ASAS::NET '(fcntl error)' faily non blocking  " , ASAS_ERR_BLOCKING_FAIL);
  if(fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0 )ASAS_SET_ERR_AND_RETURN(ASAS_ERR_BLOCKING_FAIL , "ASAS:NET (eror fcntl F_SETFL) faily non blocking ",ASAS_ERR_BLOCKING_FAIL);

  return 0;
}


static asas_epoll_fd_t socket_fd(const char*ip ,const char *port  , int socket_type , int famly ){
  if(LIKELY(port == NULL))ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS , "ASAS::NET (error socket_fd) port faild" , ASAS_ERR_INVALID_ARGS );
  
  struct addrinfo hints , *res, *p;
  memset(&hints,0,sizeof(hints));

  
  asas_epoll_fd_t fd = -1;
  int y = 1;
  hints.ai_family = famly;
  hints.ai_socktype = socket_type;
  hints.ai_flags = (ip == NULL) ? AI_PASSIVE : 0;

  if(getaddrinfo(ip , port , &hints , &res) != 0) ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ADRRINFO_FAIL, "[NET-SOCKET] getaddrinfo failed.", ASAS_ERR_ADRRINFO_FAIL);
  
  for(p = res ; p != NULL ; p = p->ai_next){
    fd = socket(p->ai_family , p->ai_socktype | SOCK_NONBLOCK  , p->ai_protocol);
    if(fd < 0) continue;

    setsockopt(fd ,SOL_SOCKET , SO_REUSEADDR ,&y , sizeof(int) );

       if (p->ai_family == AF_INET6) {
            int no = 0;
            setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));
        }

       if(bind(fd , p->ai_addr , p->ai_addrlen) == 0)  break;
       ASAS_EPOLL_CLOSE(fd);
       fd = -1;
  }
  if(p == NULL){
    freeaddrinfo(res);
    return -55; // for now 
  }
  
     if(p->ai_socktype == SOCK_DGRAM ){
      freeaddrinfo(res);
      return fd ;
    }
    
     freeaddrinfo(res);
 
    if(listen(fd , 100)){
      ASAS_SET_ERR_AND_RETURN(ASAS_ERR_LISTEN_FAIL, "ASAS::NET listen fail " , ASAS_ERR_LISTEN_FAIL);
    }
  return fd;
}

socket_t* init_socket(config_t *config){
  if(UNLIKELY(config == NULL || config->ip == NULL)){
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
      "[Asas::init_socket] config is NULL or ip is empty or invalid", NULL);
  }

  socket_t* head = NULL;
  socket_t* tail = NULL;
  int family;
  char* ip = config->ip->ip;

  if(config->ip->flags & IPANY){
    family = AF_UNSPEC;
    ip = NULL;
  } else if(config->ip->flags & IPV4){
    family = AF_INET;
  } else if(config->ip->flags & IPV6){
    family = AF_INET6;
  } else {
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
      "[Asas::init_socket] ip family flags not set", NULL);
  }

  for(port_t *res = config->port; res != NULL; res = res->next){
    if(!(res->flags & (TCP | UDP))) continue;

    int socket_type = (res->flags & TCP) ? SOCK_STREAM : SOCK_DGRAM;
    asas_epoll_fd_t fd = socket_fd(ip, res->port, socket_type, family);
    if(fd < 0) continue;

    socket_t* node = (socket_t*)malloc(sizeof(socket_t));
    if(UNLIKELY(node == NULL)){
      ASAS_EPOLL_CLOSE(fd);
      ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL, "ASAS::NET (error, malloc)", NULL);
    }

    node->fd    = fd;
    node->kind = SOCKET;
    node->flags = (res->flags & TCP) ? TCP : UDP;
    node->next  = NULL;

    if(tail) tail->next = node;
    else head = node;
    tail = node;
  }

  return head;
}
