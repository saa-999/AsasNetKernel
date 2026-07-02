#include "Memory/Model/Fast/conn_pool.h"
#include "Memory/Model/Fast/Core/sys_alloc.h"
#include <stdlib.h>



connPool_t* init_conn_pool(size_t  capacity){
    if(capacity== 0) {
        return NULL;
    }

    size_t pageSize = get_os_page_size();
    size_t node_size = sizeof(conn_node_t);
    size_t init_bytes = node_size * capacity;
    size_t page = (init_bytes + pageSize -1) / pageSize;
    size_t bytes_allocated = page * pageSize;
    size_t optimal_capacity = bytes_allocated / node_size;


           connPool_t *pool = (connPool_t *) malloc(sizeof(connPool_t));
           if(pool==NULL)return NULL;

           pool->pool_array = (conn_node_t*)asasPoolInit(node_size,
            optimal_capacity);
           if(pool->pool_array == NULL){
           free(pool);
           return NULL;
           }

           pool->free_head = pool->pool_array;
           pool->available_count = optimal_capacity;
           pool->capacity = optimal_capacity;

           for(size_t i =0; i < optimal_capacity - 1 ;i++ ){
           pool->pool_array[i].next = &pool->pool_array[i+1];
           }
           pool->pool_array[optimal_capacity -1].next = NULL;
           return pool;

}
