#include "Memory/Model/Fast/conn_pool.h"
#include "Memory/Model/Fast/Core/sys_alloc.h"
#include "asas_kerror.h"
#include "compiler.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdio.h>


static size_t get_optimal_capacity(size_t node_size, size_t capacity) {
    size_t pageSize = get_os_page_size();
    size_t init_bytes = node_size * capacity;
    size_t pages = (init_bytes + pageSize - 1) / pageSize;
    size_t bytes_allocated = pages * pageSize;
    return bytes_allocated / node_size;
}

connPool_t* init_conn_pool(size_t capacity) {
    if (UNLIKELY(capacity == 0 ) ){
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[init_conn_pool] Invalid capacity: cannot be zero.", NULL);
    }

    size_t optimal_capacity = get_optimal_capacity(sizeof(conn_node_t), capacity);

    connPool_t *pool = (connPool_t *) malloc(sizeof(connPool_t));
    if (UNLIKELY(pool == NULL)){
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL, "[init_conn_pool] Fatal: malloc failed to allocate connPool_t structure.", NULL);
    }

    pool->pool_array = (conn_node_t *) asasPoolInit(sizeof(conn_node_t), optimal_capacity);
    if (UNLIKELY(pool->pool_array == NULL)) {
        free(pool);
        return NULL;
    }

    pool->free_head = pool->pool_array;
    pool->available_count = optimal_capacity;
    pool->capacity = optimal_capacity;

    for (size_t i = 0; i < optimal_capacity - 1; i++) {
        pool->pool_array[i].next = &pool->pool_array[i + 1];
    }
    pool->pool_array[optimal_capacity - 1].next = NULL;

    return pool;
}
conn_node_t* rent_conn_node(connPool_t *pool){
    if(UNLIKELY_RENT_FAIL(pool)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_POOL_EMPTY, "[rent_conn_node] Critical: Connection pool is exhausted.", NULL);
    }

    ASAS_CHECK_POOL_WARNING(pool , "connPool" );


    conn_node_t* rent_node = pool->free_head;
    pool->free_head = rent_node->next;
    pool->available_count--;
    rent_node->next = NULL;
    return rent_node;
}
void return_conn_node(connPool_t *pool, conn_node_t *node){
    if(UNLIKELY_RETURN_FAIL(pool, node)){
     ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[return_conn_node] Invalid pool or node pointer passed to free.");
    }



    ASAS_CHECK_POOL_RECOVERY(pool , "connPool");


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
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[init_data_pool] Invalid capacity: cannot be zero.", NULL);
    }

    size_t optimal_capacity = get_optimal_capacity(sizeof(data_node_t), capacity);

    dataPool_t *pool = (dataPool_t *) malloc(sizeof(dataPool_t));
    if (UNLIKELY(pool == NULL)){
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL, "[init_data_pool] Fatal: malloc failed to allocate dataPool_t structure.", NULL);
    }

    pool->pool_array = (data_node_t *) asasPoolInit(sizeof(data_node_t), optimal_capacity);
    if (UNLIKELY(pool->pool_array == NULL  )) {
        free(pool);
        return NULL;
    }

    pool->free_head = pool->pool_array;
    pool->available_count = optimal_capacity;
    pool->capacity = optimal_capacity;

    for (size_t i = 0; i < optimal_capacity - 1; i++) {
        pool->pool_array[i].next = &pool->pool_array[i + 1];
    }
    pool->pool_array[optimal_capacity - 1].next = NULL;

    return pool;
}
data_node_t* rent_data_node(dataPool_t *pool){
    if(UNLIKELY_RENT_FAIL(pool)) {
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_POOL_EMPTY, "[rent_data_node] Critical: Data pool is exhausted.", NULL);
    }


    ASAS_CHECK_POOL_WARNING(pool , "DataPool");

     data_node_t* rent_node = pool->free_head;
     pool->free_head = rent_node->next;
     pool->available_count--;

     rent_node->next = NULL;
     return rent_node;
}
void return_data_node(dataPool_t *pool, data_node_t *node){
   if(UNLIKELY_RETURN_FAIL(pool, node)){
   ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[return_data_node] Invalid pool or node pointer passed to free.");
   }


   ASAS_CHECK_POOL_RECOVERY(pool , "DatePool");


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
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[init_ip_pool] Invalid capacity: cannot be zero.", NULL);
        }
        size_t optimal_capacity = get_optimal_capacity(sizeof(ip_node_t), capacity);

        ipPool_t* pool = (ipPool_t*) malloc(sizeof(ipPool_t));
        if (UNLIKELY(pool == NULL)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL, "[init_ip_pool] Fatal: malloc failed to allocate ipPool_t structure.", NULL);
        }

        pool->pool_array = (ip_node_t*) asasPoolInit(sizeof(ip_node_t), optimal_capacity);
        if (UNLIKELY(pool->pool_array == NULL)) {
            free(pool);
            return NULL;
        }
        pool->free_head = pool->pool_array;
        pool->available_count = optimal_capacity;
        pool->capacity = optimal_capacity;
        for (size_t i = 0; i < optimal_capacity - 1; i++) {
            pool->pool_array[i].next = &pool->pool_array[i + 1];
        }
        pool->pool_array[optimal_capacity - 1].next = NULL;
        return pool;
    }

ip_node_t* rent_ip_node(ipPool_t*pool){
    if(UNLIKELY_RENT_FAIL(pool)) {
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_POOL_EMPTY, "[rent_ip_node] Critical: IP pool is exhausted.", NULL);
    }

    ASAS_CHECK_POOL_WARNING(pool , "IpPool");


    ip_node_t* node = pool->free_head;
    pool->free_head = node->next;
    pool->available_count--;
    node->next =NULL;
    return node;
}

void return_ip_node(ipPool_t *pool, ip_node_t *node){
    if(UNLIKELY_RETURN_FAIL(pool, node)) {
    ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, "[return_ip_node] Invalid pool or node pointer passed to free.");
    }

    ASAS_CHECK_POOL_RECOVERY(pool,"IpPool");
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
