#ifndef ASAS_CONN_POOL_H
#define ASAS_CONN_POOL_H
#include "asas/core/compiler.h"
#include "asas/core/asas_kerror.h"
#include "asas/core/asas_platform.h"
#include "asas/core/macro.h"

#include <stdint.h>
#include <stddef.h>

#include <stdio.h>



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


#define FLAG_WARNING_ISSUED 0x01
#define ASAS_WARN_SHIFT 4

#define ASAS_CHECK_POOL_WARNING(p ,strErr ) \
    do { \
        if(UNLIKELY(((p)->available_count <= (p)->warning_threshold) && \
                    !((p)->status_flags & FLAG_WARNING_ISSUED))) { \
                ASAS_SET_ERR_NON_RETURN(ASAS_ERR_POOL_LOW,strErr); \
            (p)->status_flags |= FLAG_WARNING_ISSUED; \
        } \
    } while (0)


#define ASAS_CHECK_POOL_RECOVERY(p , str) \
    do { \
        if(UNLIKELY( ((p)->status_flags & FLAG_WARNING_ISSUED) && \
                     ((p)->available_count > ((p)->warning_threshold)) )) { \
            ASAS_SET_ERR_NON_RETURN(ASAS_ERR_POOL_RECOVERED,str); \
            (p)->status_flags &= ~FLAG_WARNING_ISSUED; \
        } \
    } while (0)




#define ASAS_IP_NODE_PADDING 516

#define ASAS_CONN_DEFAULT 4096

typedef struct data_node data_node_t;
typedef struct conn_node conn_node_t;
typedef struct  ip_node ip_node_t;

typedef struct memory_chunk memory_chunk_t ;


struct ip_node {
    ip_node_t* next;
    size_t payload_len;

    uint8_t buff[MTU]; 

    uint8_t _reserved_padding[ASAS_IP_NODE_PADDING];
};
typedef struct ipPool {
    ip_node_t * pool_array;
    ip_node_t * free_head;

    size_t available_count;
    size_t capacity;

    uint8_t status_flags;
    uint32_t warning_threshold;

    uint8_t reserved_padding[3];
}ipPool_t;

struct ASAS_NODE_ALIGN conn_node {
    asas_epoll_fd_t fd;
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

    uint8_t status_flags;
    uint32_t warning_threshold;

    uint8_t reserved_padding[3];
} connPool_t;

typedef struct dataPool{
    data_node_t *pool_array;
    data_node_t *free_head;

    size_t available_count;
    size_t capacity;

    uint8_t status_flags;
    uint32_t warning_threshold;

    uint8_t reserved_padding[3];
} dataPool_t;

connPool_t* init_connPool_t(size_t capacity);


static inline conn_node_t* rent_conn_node(connPool_t *pool){
    if(UNLIKELY_RENT_FAIL(pool)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_POOL_EMPTY,"[Asas::ConnPool] FATAL: Pool depleted. Cannot rent connection node.", NULL);
    }

    ASAS_CHECK_POOL_WARNING(pool , "[Asas::ConnPool] WARN: Capacity threshold breached. Starvation imminent." );


    conn_node_t* rent_node = pool->free_head;
    pool->free_head = rent_node->next;
    pool->available_count--;
    rent_node->next = NULL;
    return rent_node;
}

void return_conn_node(connPool_t *pool, conn_node_t *node);
void free_connPool_t(connPool_t *pool);

dataPool_t* init_dataPool_t(size_t capacity);


static inline data_node_t* rent_data_node(dataPool_t *pool){
    if(UNLIKELY_RENT_FAIL(pool)) {
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_POOL_EMPTY, "[Asas::DataPool] FATAL: Pool depleted. Data node allocation blocked.", NULL);
    }


    ASAS_CHECK_POOL_WARNING(pool ,"[Asas::DataPool] WARN: Low memory threshold reached. Buffer starvation risk.");

     data_node_t* rent_node = pool->free_head;
     pool->free_head = rent_node->next;
     pool->available_count--;

     rent_node->next = NULL;
     return rent_node;
}

void return_data_node(dataPool_t *pool, data_node_t *node);
void free_dataPool_t(dataPool_t *pool);

ipPool_t* init_ipPool_t(size_t capacity);


static inline ip_node_t* rent_ip_node(ipPool_t*pool){
    if(UNLIKELY_RENT_FAIL(pool)) {
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_POOL_EMPTY,"[Asas::IpPool] FATAL: Pool depleted. IP tracking node unavailable.", NULL);
    }

    ASAS_CHECK_POOL_WARNING(pool , "[Asas::IpPool] WARN: Capacity critical. IP tracking pool near exhaustion.");


    ip_node_t* node = pool->free_head;
    pool->free_head = node->next;
    pool->available_count--;
    node->next =NULL;
    return node;
}


void return_ip_node(ipPool_t *pool , ip_node_t *node);
void free_ipPool_t(ipPool_t *pool);



#endif
