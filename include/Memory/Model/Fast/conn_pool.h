#ifndef ASAS_CONN_POOL_H
#define ASAS_CONN_POOL_H

#include <stdint.h>
#include <stddef.h>
#include "compiler.h"



#if defined(__x86_64__) || defined(__aarch64__)
    #define ASAS_NODE_ALIGN
#elif defined(__i386__) || defined(__arm__)
    #define ASAS_NODE_ALIGN __attribute__((aligned(32)))
#else
    #define ASAS_NODE_ALIGN
    #warning "Asas ConnPool: Unknown processor architecture detected. Defaulting to safe memory alignment parameters."
#endif
#define UNLIKELY_RENT_FAIL(p) \
    UNLIKELY((p) == NULL || (p)->pool_array == NULL || (p)->available_count == 0 )

#define UNLIKELY_RETURN_FAIL(p,n) \
    UNLIKELY((p) == NULL || (n) == NULL || (p)->pool_array == NULL )


#define ASAS_CONN_DEFAULT 4096

typedef struct data_node data_node_t;
typedef struct conn_node conn_node_t;
typedef struct  ip_node ip_node_t;

struct ip_node {
    ip_node_t* next;
    uint32_t payload_len;

    uint8_t buff[1516];
};
typedef struct ipPool {
    ip_node_t * pool_array;
    ip_node_t * free_head;
    size_t available_count;
    size_t capacity;
}ipPool_t;

struct ASAS_NODE_ALIGN conn_node {
    int32_t fd;
    uint8_t status;
    uint32_t events;
    data_node_t *data_link;
    conn_node_t *next;
};

    struct data_node {
        data_node_t *next;
        void *data;
    };


typedef struct connPool {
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

ipPool_t* init_ip_pool(size_t capacity);
ip_node_t *rent_ip_node(ipPool_t *pool );
void return_ip_node(ipPool_t *pool , ip_node_t *node);
void free_ip_pool(ipPool_t *pool);

#endif
