#ifndef ASAS_EPOLL_H
#define ASAS_EPOLL_H




#include <stdint.h>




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
void asas_destroy(AsasEpollEngine* engine);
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
int asas_wait(AsasEpollEngine*engine , int timeout_ms , asas_event_t *events , int max_events );





#endif /* ASAS_EPOLL_H */
