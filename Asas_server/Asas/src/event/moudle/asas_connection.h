#ifndef ASAS_CONNECTION_H
#define ASAS_CONNECTION_H

#include <stdint.h>
#include "../../../asas_config.h"

#include <sys/socket.h>
#include "asas_epoll_hed.h"
// time 
#include <time.h>
enum SessionState{
    SESSION_FREE = 0,
    SESSION_ACTIVE = 1,
    SESSION_CLOSED = 2
};
typedef struct AsasSessionP{

    void* user_date;
    int fd ;
    time_t login_time;
    time_t last_active_time;

    asas_event_t *event;
    struct sockaddr_storage client_addr;
    enum SessionState state;
}


#endif // ASAS_CONNECTION_H