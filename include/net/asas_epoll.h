#ifndef ASAS_EPOLL_H   
#define ASAS_EPOLL_H



#include <sys/epoll.h>
#include <stdint.h>
#include "../../mem.h"

// Event READY AND INPUT FLAGS ASAS_EPOLL

#define ASAS_PLLIN 0x001 // new clinet connection or data to read
#define ASAS_POLLPRI 0x002 // urgent data to read (not used in this context)
#define ASAS_POLLRDNORM 0x040 // normal data to read
#define ASAS_POLLRDBAND 0x080 // priority data to read (not used in this context)

// Event output and wirte flags
#define ASAS_POLLOUT 0x004 // ready for output (write)
#define ASAS_POLLWRNORM 0x100 // normal data can be written
#define ASAS_POLLWRBAND 0x200 // priority data can be written ( 

// Event error and hangup flags
#define ASAS_POLLERR 0x008 // error condition
#define ASAS_POLLHUP 0x010 // hang up (peer closed connection)
#define ASAS_POLLNVAL 0x020 // invalid request: fd not open

#define ASAS_POLLRDHUP 0x2000 // peer closed connection (since Linux 2.6.17)

#define ASAS_POLLEXCLUSIVE 0x10000000 // exclusive wakeup mode (since Linux 3.5)
#define ASAS_POLLONESHOT 0x40000000 // one-shot behavior (since Linux 2.6.2)
#define ASAS_POLLET 0x80000000 // edge-triggered behavior (since Linux 2.6.2)

#define ASAS_CTL_ADD 1 // Add a file descriptor to the epoll instance
#define ASAS_CTL_DEL 2 // Remove a file descriptor from the epoll instance
#define ASAS_CTL_MOD 3 // Modify the event associated with a file descriptor in the ep



// ===========================================
// ASAS date structure for epoll events
//=============================================




typedef union asas_data {
    void *ptr; // User data pointer
    int fd; // File descriptor
    uint32_t u32; // 32-bit unsigned integer
    uint64_t u64; // 64-bit unsigned integer
} asas_data_t;    



typedef struct asas_event {
    uint32_t events; // Epoll events
    asas_data_t data; // User data
}asas_event_t;  // rm -> __attribute__((packed)) 

// struct is Qpaque Struct Pattern for Epoll Engine src/event/moudle/asas_epoll.c
typedef struct  AsasEpollEngine AsasEpollEngine; 

/**
 * @brief Create an ASAS Epoll Engine instance
 * @param max_events The maximum number of events that can be handled simultaneously
 * @return Pointer to the created AsasEpollEngine instance, or NULL on failure
 */
AsasEpollEngine* asas_create(int max_events);

/**
 * @brief Destroy an ASAS Epoll Engine instance and free its resources
 * @param engine Pointer to the AsasEpollEngine instance to destroy
 */
void asas_destroy(AsasEpollEngine* engine, AsasMeme_t pool);
/**
 * @brief Control the ASAS Epoll Engine by adding, modifying, or deleting file descriptors
 * @param engine Pointer to the AsasEpollEngine instance
 * @param op Operation to perform (ASAS_CTL_ADD, ASAS_CTL_DEL, ASAS_CTL_MOD)
 * @param fd File descriptor to control
 * @param flags Event flags (combination of ASAS_PLLIN, ASAS_POLLOUT, etc.)
 * @param user_data User data pointer to associate with the file descriptor
 * @return 0 on success, -1 on failure
 */
    int asas_control(AsasEpollEngine* engine , int op , int fd ,uint32_t flags , void *user_data );
/**
 * @brief Wait for events on the ASAS Epoll Engine
 * @param engine Pointer to the AsasEpollEngine instance
 * @param timeout_ms Timeout in milliseconds (negative for infinite wait)
 * @param events Array to store the triggered events
 * @return Number of events triggered, or -1 on failure
 */
int asas_wait(AsasEpollEngine*engine , int timeout_ms , asas_event_t *events );





#endif /* ASAS_EPOLL_H */
