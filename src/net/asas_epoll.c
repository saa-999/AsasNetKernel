/*
 *  
 *  file that handles asynchronous operations
 *
 *
 *
 * 
 */



#include "../../../include/event.model/asas_epoll.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
struct AsasEpollEngine{
    int epoll_fd;
    int max_event;
    struct epoll_event *internal_events;
};

#define ASAS_EPOLL_MAX_LIMIT 65536

AsasEpollEngine * asas_create(int max_events){
   if(max_events <= 0 || max_events > ASAS_EPOLL_MAX_LIMIT) return NULL;
   AsasMeme_t pool = asmem(sizeof(AsasEpollEngine));
   if(pool == NULL) perror("[EE] Asas Memore pool Failed "); return NULL;
   AsasEpollEngine * engine = (AsasEpollEngine*)asmem_alloc(pool , sizeof(AsasEpollEngine));
   if(engine == NULL){
   perror("[EE] Asas Memore alloc Failed");
   return NULL
   
   }
  
   engine->epoll_fd = epoll_create1(EPOLL_CLOEXEC);
   if(engine->epoll_fd == -1){
    perror("[EE] Failed to create epoll");
    asas_mem_control(ASAS_MEMORY_FREE_LARGE |  ASAS_MEMORY_FREE | ASAS_MEMORY_RESET , pool);
    free(engine);
    return NULL;
   }
   engine->max_event = max_events;

   engine->internal_events = (struct  epoll_event*)calloc(max_events , sizeof(struct epoll_event)); 
   
   if(engine->internal_events == NULL){
    perror("[EE] Failed to allocate internal events");
    close(engine->epoll_fd);
    asas_mem_control(ASAS_MEMORY_FREE_LARGE |  ASAS_MEMORY_FREE | ASAS_MEMORY_RESET , pool);
    free(engine);
    return NULL;
   }
   
   return engine;
}
void asas_destroy(AsasEpollEngine * engine, AsasMeme_t pool){
   if(engine == NULL) return;
   if(engine->internal_events != NULL) free(engine->internal_events);
   if(engine->epoll_fd != -1) close(engine->epoll_fd);
   asas_mem_control(ASAS_MEMORY_FREE_LARGE |  ASAS_MEMORY_FREE | ASAS_MEMORY_RESET , pool);
   free(engine);
}

int asas_control(AsasEpollEngine* engine , int op , int fd ,uint32_t flags , void *user_data ){

    if(engine == NULL || fd < 0) return -1;

    struct epoll_event event ;
    event.events = flags;
    event.data.ptr = user_data;
    
    int sys_op = -1;
    switch(op){
        case ASAS_CTL_ADD: sys_op = EPOLL_CTL_ADD; break;
        case ASAS_CTL_MOD: sys_op = EPOLL_CTL_MOD; break;
        case ASAS_CTL_DEL: sys_op = EPOLL_CTL_DEL; break;
        default: return -1;
    }

    if(epoll_ctl(engine->epoll_fd , sys_op , fd , &event) == -1){
        return -1;
    }
    return 0;
    }
    

int asas_wait(AsasEpollEngine*engine , int timeout_ms , asas_event_t *events ){
  if(engine == NULL || events == NULL) return -1;
   
  int n_ready = epoll_wait(engine->epoll_fd , engine->internal_events , engine->max_event , timeout_ms);
  
  if(n_ready == -1){
    if(errno == EINTR) return 0;
    return -1;
  }

  for(int i = 0 ; i < n_ready ; i++){
    events[i].events = engine->internal_events[i].events;
    events[i].data = *(asas_data_t*)&engine->internal_events[i].data;

  }
  return n_ready;
}
