#ifndef ASAS_EVENTS_H
#define ASAS_EVENTS_H

#include "asas_platform.h"
#include <stdint.h>

#if defined (__linux__) || defined (__gnu_linux__)
    #include <sys/epoll.h>
#elif defined(_WIN32) || defined(_WIN64)
    #include "event/model/wepoll/wepoll.h"
#endif

typedef union asas_data {
    void *ptr;
    int fd;
    uint32_t u32;
    uint64_t u64;
} asas_data_t;

typedef struct asas_event {
    uint32_t events;
    asas_data_t data;
} asas_event_t;


typedef struct AsasEngine {
    asas_epoll_fd_t fd ;
    int max_event;
    struct epoll_event *internal_events;
} AsasEngine_t;

#endif
