#include "asas/event/epoll.h"
#include "asas/compiler.h"
#include "asas/kerror.h"
#include "asas/platform.h"
#include "asas/event/events.h"
#if defined (_WIN32) || defined (_WIN64)
#include "wepoll.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <stddef.h>

#define ASAS_EPOLL_MAX_LIMIT 65536


AsasEngine_t * asas_create(int max_events){
   if(UNLIKELY(max_events <= 0 || max_events > ASAS_EPOLL_MAX_LIMIT)){
      ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::asas_create] Fatal: max_events out of bounds.", NULL);
   }

   size_t engine_size = sizeof(AsasEngine_t);
   size_t engine_array_size = max_events * sizeof(struct epoll_event);
   size_t total_alloc_size = engine_size + engine_array_size;

   void* raw_memory = malloc(total_alloc_size);
   if(UNLIKELY(raw_memory == NULL)){
   ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL,"[ASAS::asas_create] Fatal: Failed to allocate AsasEpollEngine structure. ", NULL);
   }
   AsasEngine_t* engine = (AsasEngine_t *)raw_memory;

   engine->internal_events = (struct epoll_event *)(((uint8_t *)raw_memory) + engine_size);

   engine->fd = epoll_create1(EPOLL_CLOEXEC);
   if(UNLIKELY(FD_RETURN(engine->fd))){
    free(raw_memory);
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_CREATE_FAIL,"[ASAS::asas_create] Fatal: epoll_create1 failed to initialize.", NULL);
   }
   engine->max_event = max_events;


   return engine;
}
void asas_destroy(AsasEngine_t * engine){
   if(UNLIKELY(engine == NULL)) ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS,"[ASAS::asas_destroy] can't AsasEpollEngine by null ");
   if(LIKELY(!FD_RETURN(engine->fd))) {
       ASAS_EPOLL_CLOSE(engine->fd);
   }
   free(engine);
}

int asas_control(AsasEngine_t* engine , int op , asas_epoll_fd_t fd ,uint32_t flags , void *user_data ){

	if (UNLIKELY(engine == NULL || FD_RETURN(engine->fd))) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::asas_control] Invalid arguments: engine is NULL or fd is negative.", -1);
    }

    struct epoll_event event = {0};
    struct epoll_event *ev_ptr = NULL;

    if(LIKELY(op != ASAS_CTL_DEL)){
    event.events = flags;
    event.data.ptr = user_data;
    ev_ptr = &event;
    }


    if(UNLIKELY(epoll_ctl(engine->fd , op , fd , ev_ptr) == -1)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_CREATE_FAIL, "[ASAS::epoll_ctl] Fatal: Failed to execute control operation on epoll instance.", -1);
    }

    return 0;
    }


int asas_wait(AsasEngine_t*engine , int timeout_ms , asas_event_t *events , int max_events){
  if(UNLIKELY(engine == NULL || events == NULL ||  max_events == 0)) {
     ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::asas_wait] Fatal: engine or events array is NULL.", -1);
  }
  int fetch_count = (max_events < engine->max_event) ? max_events : engine->max_event;

  int n_ready = epoll_wait(engine->fd , engine->internal_events , fetch_count , timeout_ms);
   

  if(UNLIKELY(n_ready < 0)){
    if(errno == EINTR){
       return 0;
      }

   ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_WAIT_FAIL, "[ASAS::epoll_wait] Fatal: Failed to wait for events.", ASAS_ERR_EPOLL_WAIT_FAIL);
  }

  for(int i = 0 ; i < n_ready ; i++){
      events[i].events = engine->internal_events[i].events;
      events[i].data.ptr = engine->internal_events[i].data.ptr;
  }
  return n_ready;
}
