#include "Memory/Model/Fast/conn_pool.h"
#include "Memory/Model/Fast/Core/sys_alloc.h"
#include "compiler.h"

#include "asas_kerror.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>



static inline size_t get_optimal_capacity(size_t node_size, size_t capacity) {
    size_t pageSize = get_os_page_size();
    size_t init_bytes = node_size * capacity;
    size_t bytes_allocated = (init_bytes + pageSize -1 ) & ~(pageSize -1);
    return bytes_allocated / node_size;
}

connPool_t* init_conn_pool(size_t capacity) {
    if (UNLIKELY(capacity == 0 ) ){
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::init_conn_pool] Invalid capacity: cannot be zero.", NULL);
    }

    size_t optimal_capacity = get_optimal_capacity(sizeof(conn_node_t), capacity);
    connPool_t *pool = (connPool_t *) malloc(sizeof(connPool_t));
    if (UNLIKELY(pool == NULL)){
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL, "[ASAS::init_conn_pool] Fatal: malloc failed to allocate connPool_t structure.", NULL);
    }

    pool->pool_array = (conn_node_t *) asasPoolInit(sizeof(conn_node_t), optimal_capacity);
    if (UNLIKELY(pool->pool_array == NULL)) {
        free(pool);
        return NULL;
    }

    pool->free_head = pool->pool_array;
    pool->available_count = optimal_capacity;
    pool->capacity = optimal_capacity;
    pool->warning_threshold = optimal_capacity  >> ASAS_WARN_SHIFT;
    pool->status_flags = 0;

    for (size_t i = 0; i < optimal_capacity - 1; i++) {
        pool->pool_array[i].next = &pool->pool_array[i + 1];
    }
    pool->pool_array[optimal_capacity - 1].next = NULL;

    return pool;
}

void return_conn_node(connPool_t *pool, conn_node_t *node){
    if(UNLIKELY_RETURN_FAIL(pool, node)){
     ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[Asas::ConnPool] Invalid pool or node pointer passed to free.");
    }


     if(node->status == 0) ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::ConnPool] Critical: Attempted to double-free a connection node.");
    ASAS_CHECK_POOL_RECOVERY(pool , "[Asas::ConnPool] INFO: Capacity recovered. Connection starvation averted.");


    node->next = pool->free_head;
    pool->free_head = node;
    pool->available_count++;
    node->data_link = NULL;
    node->events =0;
    node->fd = 0;
    node->status =0;
}
void free_conn_pool(connPool_t *pool){
    if(pool == NULL)return;
    if(pool->pool_array != NULL){
        size_t node_size = sizeof(conn_node_t);
        size_t total_size = ASAS_TOTAL_SIZE(node_size
                ,pool->capacity);

        asasPoolFree((conn_node_t*)pool->pool_array , total_size);
    }
    free(pool);
}
dataPool_t* init_data_pool(size_t capacity) {
    if (UNLIKELY(capacity == 0 )) {
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::init_data_pool] Invalid capacity: cannot be zero.", NULL);
    }

    size_t optimal_capacity = get_optimal_capacity(sizeof(data_node_t), capacity);

    dataPool_t *pool = (dataPool_t *) malloc(sizeof(dataPool_t));
    if (UNLIKELY(pool == NULL)){
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL, "[ASAS::init_data_pool] Fatal: malloc failed to allocate dataPool_t structure.", NULL);
    }

    pool->pool_array = (data_node_t *) asasPoolInit(sizeof(data_node_t), optimal_capacity);
    if (UNLIKELY(pool->pool_array == NULL  )) {
        free(pool);
        return NULL;
    }

    pool->free_head = pool->pool_array;
    pool->available_count = optimal_capacity;
    pool->capacity = optimal_capacity;
    pool->warning_threshold = optimal_capacity >> ASAS_WARN_SHIFT;
    pool->status_flags = 0;

    for (size_t i = 0; i < optimal_capacity - 1; i++) {
        pool->pool_array[i].next = &pool->pool_array[i + 1];
    }
    pool->pool_array[optimal_capacity - 1].next = NULL;

    return pool;
}

void return_data_node(dataPool_t *pool, data_node_t *node){
   if(UNLIKELY_RETURN_FAIL(pool, node)){
   ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[Asas::DataPool] Invalid pool or node pointer passed to free.");
   }

   if(node->data == NULL) {
        ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::DataPool] Critical: Attempted to double-free a data node.");
    }

   ASAS_CHECK_POOL_RECOVERY(pool , "[Asas::DataPool] INFO: Memory pressure alleviated. Buffer capacity restored.");


    node->next = pool->free_head;
    pool->free_head = node;
    pool->available_count++;
    node->data = NULL;
}
void free_data_pool(dataPool_t *pool){
    if(pool == NULL)return ;

    if(pool->pool_array != NULL){
        size_t node_size = sizeof(data_node_t);
        size_t total_size = ASAS_TOTAL_SIZE(node_size,pool->capacity);
        asasPoolFree((data_node_t*)pool->pool_array,total_size);
    }
    free(pool);
    }

      ipPool_t* init_ip_pool(size_t capacity){
        if (UNLIKELY(capacity == 0)) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::init_ip_pool] Invalid capacity: cannot be zero.", NULL);
        }
        size_t optimal_capacity = get_optimal_capacity(sizeof(ip_node_t), capacity);

        ipPool_t* pool = (ipPool_t*) malloc(sizeof(ipPool_t));
        if (UNLIKELY(pool == NULL)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL, "[ASAS::init_ip_pool] Fatal: malloc failed to allocate ipPool_t structure.", NULL);
        }

        pool->pool_array = (ip_node_t*) asasPoolInit(sizeof(ip_node_t), optimal_capacity);
        if (UNLIKELY(pool->pool_array == NULL)) {
            free(pool);
            return NULL;
        }
        pool->free_head = pool->pool_array;
        pool->available_count = optimal_capacity;
        pool->capacity = optimal_capacity;
        pool->warning_threshold = optimal_capacity >> ASAS_WARN_SHIFT;
        pool->status_flags = 0;

        for (size_t i = 0; i < optimal_capacity - 1; i++) {
            pool->pool_array[i].next = &pool->pool_array[i + 1];
        }
        pool->pool_array[optimal_capacity - 1].next = NULL;
        return pool;
    }



void return_ip_node(ipPool_t *pool, ip_node_t *node){
    if(UNLIKELY_RETURN_FAIL(pool, node)) {
    ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[Asas::IpPool] Invalid pool or node pointer passed to free.");
    }

    if(node->payload_len == 0) {
        ASAS_SET_ERR_VOID(ASAS_ERR_DOUBLE_FREE, "[Asas::IpPool] Critical: Attempted to double-free an IP node.");
    }

    ASAS_CHECK_POOL_RECOVERY(pool,"[Asas::IpPool] INFO: Tracking capacity recovered. Pool stabilized.");

    node->next = pool->free_head;
    pool->free_head = node;
    pool->available_count++;
    node->payload_len = 0;
}


void free_ip_pool(ipPool_t *pool){
    if(pool==NULL) return;
    if(pool->pool_array != NULL){
        size_t node_size = sizeof(ip_node_t);
         size_t total_size = ASAS_TOTAL_SIZE(node_size,pool->capacity);
         asasPoolFree((ip_node_t*)pool->pool_array, total_size);
    }
    free(pool);
}
