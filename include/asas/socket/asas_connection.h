#ifndef ASAS_CONNECTION_H
#define ASAS_CONNECTION_H

/**
 * =================================
 *  [!] The file is not ready [!]
 * =================================
 */
#include <stdint.h>
#include "asas/core/asas_config.h"

#include "asas/socket/socket.h"
#include "asas/io/asas_epoll.h"
// time 
#include <time.h>
enum SessionState{
    SESSION_FREE = 0,
    SESSION_ACTIVE = 1,
    SESSION_CLOSED = 2
};
typedef struct AsasSession {

    void* user_date;
    int fd ;
    time_t login_time;
    time_t last_active_time;

    // i rm this because we can get event from epoll engine by fd and then get session by fd in session manager
    // asas_event_t *event;
    struct sockaddr_storage client_addr;
    enum SessionState state;

    AsasConfig_t *config; // for get log path 

} AsasSession_t;


#endif // ASAS_CONNECTION_H