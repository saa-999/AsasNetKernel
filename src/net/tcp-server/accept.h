#ifndef ACCEPT_H
#define  ACCEPT_H

#include "asas/net/socket.h"
#include "asas/mm/net_buf.h"
#include "asas/event/events.h"
#include <sys/socket.h>
#include <unistd.h>

enum{
  CLIENT,
  SOCKET
};

typedef struct accp{
  uint8_t kind;
  asas_epoll_fd_t fd;
  struct sockaddr_storage adrr;
  socklen_t len;
  struct accp* next;
}accp_t;


AsasEngine_t *engine_attach( int max_events, socket_t *sock);

int run_acp(asas_arena_t* pool ,
	    AsasEngine_t* engine ,
	    int max_event ,
	    accp_t**out_head ,
	    asas_event_t *asEv);

#endif
