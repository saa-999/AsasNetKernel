#ifndef ASAS_CONNECTION_H
#define ASAS_CONNECTION_H

#include <stdint.h>
#include "../../../prog.h"

#include <sys/socket.h>
#include "asas_epoll_hed.h"
// time 
#include <time.h>
enum SessionStatus {
    SESSION_ACTIVE,
    SESSION_CLOSED

};
struct AsasSession{
    
    struct  sockaddr_storage *client_addr; // Client address
    socklen_t client_addr_len; // Length of client address
    asas_event_t *event; // Associated event for this session

    enum SessionStatus status; // Session status

    // Login time for session management
    time_t login_time;
    
    // file path login time 
    struct AasasObjectXmL *login_time_config; // Configuration for login time management

    int fd;

    void *user_data; // User data for session-specific information
    
    
};










#endif // ASAS_CONNECTION_H