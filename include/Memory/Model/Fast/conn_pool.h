#ifndef ASAS_CONN_POOL_H
#define ASAS_CONN_POOL_H

#include <stdint.h>
#include <stddef.h>
#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
#else
    #include <unistd.h>
#endif

#if defined(__x86_64__)
    #define ASAS_NODE_ALIGN
    #define CACHE_DATA_POOL 16
#elif defined(__aarch64__)
    #define ASAS_NODE_ALIGN
    #define CACHE_DATA_POOL 32
#elif defined(__i386__) || defined(__arm__)
    #define ASAS_NODE_ALIGN __attribute__((aligned(32)))
    #define CACHE_DATA_POOL 16
#else
    #define ASAS_NODE_ALIGN
    #define CACHE_DATA_POOL 16
    #warning "Asas ConnPool: Unknown processor architecture detected. Defaulting to safe memory alignment parameters."
#endif

#define ASAS_CONN_DEFAULT 4096

typedef struct data_node data_node_t;
typedef struct conn_node conn_node_t;

struct ASAS_NODE_ALIGN conn_node {
    int32_t fd;
    uint8_t status;
    uint32_t epoll_events;
    data_node_t *data_link;
    conn_node_t *next;
};

struct __attribute__((aligned(CACHE_DATA_POOL))) data_node {
    void *data;
    data_node_t *next;
};

typedef struct {
    conn_node_t *pool_array;
    conn_node_t *free_head;
    size_t available_count;
    size_t capacity;
} connPool_t;

typedef struct {
    data_node_t *pool_array;
    data_node_t *free_head;
    size_t available_count;
    size_t capacity;
} dataPool_t;

connPool_t* init_conn_pool(size_t capacity);
conn_node_t* rent_conn_node(connPool_t *pool);
void return_conn_node(connPool_t *pool, conn_node_t *node);
void free_conn_pool(connPool_t *pool);

dataPool_t* init_data_pool(size_t capacity);
data_node_t* rent_data_node(dataPool_t *pool);
void return_data_node(dataPool_t *pool, data_node_t *node);
void free_data_pool(dataPool_t *pool);
#endif
