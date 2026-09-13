#ifndef ASAS_EPOLL_H
#define ASAS_EPOLL_H


#include <stdint.h>
#include "event/model/asas_events.h"



AsasEngine_t* asas_create(int max_events);
void asas_destroy(AsasEngine_t* engine);
int asas_control(AsasEngine_t* engine , int op , int fd ,uint32_t flags , void *user_data );
int asas_wait(AsasEngine_t*engine , int timeout_ms , asas_event_t *events , int max_events );

#endif /* ASAS_EPOLL_H */
