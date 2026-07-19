#include "event/model/asas_epoll.h"
#include "compiler.h"
#include "asas_kerror.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#include <stddef.h>


struct AsasEpollEngine{
    int epoll_fd;
    int max_event;
    struct epoll_event *internal_events;
};

#define ASAS_EPOLL_MAX_LIMIT 65536

AsasEpollEngine * asas_create(int max_events){
   if(UNLIKELY(max_events <= 0 || max_events > ASAS_EPOLL_MAX_LIMIT)){
      ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[asas_create] Fatal: max_events out of bounds.", NULL);
   }

   AsasEpollEngine* engine = (AsasEpollEngine*)malloc(sizeof(AsasEpollEngine));
   if(engine == NULL){
   ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL,"[asas_create] Fatal: Failed to allocate AsasEpollEngine structure. ", NULL);
   }

   engine->epoll_fd = epoll_create1(EPOLL_CLOEXEC);
   if(engine->epoll_fd == -1){
    free(engine);
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_CREATE_FAIL,"[asas_create] Fatal: epoll_create1 failed to initialize.", NULL);
   }
   engine->max_event = max_events;

   engine->internal_events = (struct  epoll_event*)calloc(max_events , sizeof(struct epoll_event));

   if(engine->internal_events == NULL){
    close(engine->epoll_fd);
    free(engine);
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL,"[asas_create] Fatal: calloc failed to allocate internal_events array.", NULL);
   }

   return engine;
}
void asas_destroy(AsasEpollEngine * engine){
   if(engine == NULL) ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS,"[asas_destroy] can't AsasEpollEngine by null ");
   if(engine->internal_events != NULL) free(engine->internal_events);
   if(engine->epoll_fd != -1) close(engine->epoll_fd);
   free(engine);
}

int asas_control(AsasEpollEngine* engine , int op , int fd ,uint32_t flags , void *user_data ){

	if (UNLIKELY(engine == NULL || fd < 0)) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[asas_control] Invalid arguments: engine is NULL or fd is negative.", -1);
    }

    struct epoll_event event ;
    event.events = flags;
    event.data.ptr = user_data;

    int sys_op = -1;
    switch(op){
        case ASAS_CTL_ADD: sys_op = EPOLL_CTL_ADD; break;
        case ASAS_CTL_MOD: sys_op = EPOLL_CTL_MOD; break;
        case ASAS_CTL_DEL: sys_op = EPOLL_CTL_DEL; break;

        default:
          ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOL_FLAG_FAIL, "[asas_control] Invalid operation code: expected ASAS_CTL_ADD, MOD, or DEL.", -1);
    }

    if(epoll_ctl(engine->epoll_fd , sys_op , fd , &event) == -1){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_CREATE_FAIL, "[epoll_ctl] Fatal: Failed to execute control operation on epoll instance.", -1);
    }

    return 0;
    }


int asas_wait(AsasEpollEngine*engine , int timeout_ms , asas_event_t *events ){
  if(UNLIKELY(engine == NULL || events == NULL)) {
     ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[asas_wait] Fatal: engine or events array is NULL.", -1);
  }

  int n_ready = epoll_wait(engine->epoll_fd , engine->internal_events , engine->max_event , timeout_ms);

  if(n_ready == -1){
    if(errno == EINTR) return 0;
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_WAIT_FAIL, "[epoll_wait] Fatal: Failed to wait for events.", -1);
  }

  for(int i = 0 ; i < n_ready ; i++){
    events[i].events = engine->internal_events[i].events;
    events[i].data = *(asas_data_t*)&engine->internal_events[i].data;

  }
  return n_ready;
}
