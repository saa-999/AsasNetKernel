#define _GNU_SOURCE

#include "asas/event/epoll.h"
#include "asas/event/events.h"
#include "asas/platform.h"
#include <string.h>
#include "asas/kerror.h"
#include "asas/net/socket.h"
#include "asas/compiler.h"
#include <sys/socket.h>
#include <unistd.h>
#include "asas/mm/net_buf.h"
#include "accept.h"




AsasEngine_t *engine_attach( int max_events, socket_t *sock)
{
  if (UNLIKELY( !sock || max_events <= 0))
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
                                "ASAS::NET invalid args in engine_attach", NULL);

    AsasEngine_t *eng = asas_create(max_events);
    if (!eng)
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_NOMEM, "ASAS::NET engine create failed", NULL);

    if (UNLIKELY(asas_control(eng, ASAS_CTL_ADD, sock->fd, ASAS_POLLIN, sock) < 0)) {
        asas_destroy(eng);          
        return NULL;
    }

        
    return eng;
}

static int tcp_accept4(asas_arena_t* pool , socket_t* sock ,accp_t** out_head){
  socket_t* tmp = sock;
  accp_t* head = NULL;
  while(1){
  struct sockaddr_storage storage ;
  socklen_t len = sizeof(storage);
  memset(&storage , 0 , len);
  int fd = accept4(tmp->fd ,
		   (struct sockaddr *)&storage ,
		   &len,
		   SOCK_NONBLOCK | SOCK_CLOEXEC);

  if(UNLIKELY(fd < 0 )){
    if(errno ==  EAGAIN  || errno == EWOULDBLOCK){
      *out_head = head;
      return ASAS_ERR_WOULDBLOCK;
    }
    if(errno == EINTR || errno == ECONNABORTED){
      continue;
    }
    
       *out_head = head;
       return ASAS_ERR_ACCEPT_FAIL;
      }
   accp_t* conn = (accp_t*)asas_arena_alloc(pool , sizeof(accp_t));
   
   conn->fd = fd;
   conn->kind = CLIENT;
   conn->len = len;
   
   memcpy(&conn->adrr , &storage , len);

   conn->next = head;
   head = conn;
  }

  *out_head = head;
  return 0;
}

int run_acp(asas_arena_t* pool ,
	    AsasEngine_t* engine ,
	    int max_event ,
	    accp_t**out_head ,
	    asas_event_t *asEv){

  *out_head = NULL;

  int n = asas_wait(engine , -1 , asEv , max_event );

  if(n == 0)return 0;
  if(n < 0) return n;

  for(int i = 0 ; i < n ; i++)
    {
      socket_t * s = asEv[i].data.ptr;
      if(s->flags != TCP){
	continue;
      }

      int rc = tcp_accept4(pool , s , out_head);
      if (rc == 0 || rc == ASAS_ERR_WOULDBLOCK) continue;
      return rc;
    }

  return 0;
}
