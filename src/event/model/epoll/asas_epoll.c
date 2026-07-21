#include "event/model/epoll/asas_epoll.h"
#include "compiler.h"
#include "asas_kerror.h"
#include "asas_platform.h"

#include <complex.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/epoll.h>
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
      ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::asas_create] Fatal: max_events out of bounds.", NULL);
   }

   size_t engine_size = sizeof(struct AsasEpollEngine);
   size_t engine_array_size = max_events * sizeof(struct epoll_event);
   size_t total_alloc_size = engine_size + engine_array_size;

   void* raw_memory = malloc(total_alloc_size);
   if(UNLIKELY(raw_memory == NULL)){
   ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL,"[ASAS::asas_create] Fatal: Failed to allocate AsasEpollEngine structure. ", NULL);
   }
   AsasEpollEngine* engine = (AsasEpollEngine *)raw_memory;

   engine->internal_events = (struct epoll_event *)(((uint8_t *)raw_memory) + engine_size);

   engine->epoll_fd = epoll_create1(EPOLL_CLOEXEC);
   if(UNLIKELY(engine->epoll_fd == -1)){
    free(raw_memory);
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_CREATE_FAIL,"[ASAS::asas_create] Fatal: epoll_create1 failed to initialize.", NULL);
   }
   engine->max_event = max_events;


   return engine;
}
void asas_destroy(AsasEpollEngine * engine){
   if(UNLIKELY(engine == NULL)) ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS,"[ASAS::asas_destroy] can't AsasEpollEngine by null ");
   if(LIKELY(engine->epoll_fd != -1)) close(engine->epoll_fd);
   free(engine);
}

int asas_control(AsasEpollEngine* engine , int op , int fd ,uint32_t flags , void *user_data ){

	if (UNLIKELY(engine == NULL || fd < 0)) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::asas_control] Invalid arguments: engine is NULL or fd is negative.", -1);
    }

    struct epoll_event event = {0};
    struct epoll_event *ev_ptr = NULL;

    if(LIKELY(op != ASAS_CTL_DEL)){
    event.events = flags;
    event.data.ptr = user_data;
    ev_ptr = &event;
    }


    if(UNLIKELY(epoll_ctl(engine->epoll_fd , op , fd , &event) == -1)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_CREATE_FAIL, "[ASAS::epoll_ctl] Fatal: Failed to execute control operation on epoll instance.", -1);
    }

    return 0;
    }


int asas_wait(AsasEpollEngine*engine , int timeout_ms , asas_event_t *events , int max_events){
  if(UNLIKELY(engine == NULL || events == NULL ||  max_events == 0)) {
     ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::asas_wait] Fatal: engine or events array is NULL.", -1);
  }
  int fetch_count = (max_events < engine->max_event) ? max_events : engine->max_event;

  int n_ready = epoll_wait(engine->epoll_fd , engine->internal_events , fetch_count , timeout_ms);

  if(UNLIKELY(n_ready == -1)){
    if(errno == EINTR) return 0;
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EPOLL_WAIT_FAIL, "[ASAS::epoll_wait] Fatal: Failed to wait for events.", -1);
  }

  for(int i = 0 ; i < n_ready ; i++){
      events[i].events = engine->internal_events[i].events;
      events[i].data.ptr = engine->internal_events[i].data.ptr;
  }
  return n_ready;
}
