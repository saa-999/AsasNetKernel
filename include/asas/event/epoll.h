#ifndef ASAS_EPOLL_H
#define ASAS_EPOLL_H


#include <stdint.h>
#include "asas/event/events.h"

#ifdef __cplusplus
extern "C" {
#endif

AsasEngine_t* asas_create(int max_events);
void asas_destroy(AsasEngine_t* engine);
int asas_control(AsasEngine_t* engine , int op , asas_epoll_fd_t fd ,uint32_t flags , void *user_data );
int asas_wait(AsasEngine_t*engine , int timeout_ms , asas_event_t *events , int max_events );

#ifdef __cplusplus
}
#endif

#endif /* ASAS_EPOLL_H */
