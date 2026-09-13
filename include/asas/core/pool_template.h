#ifndef ASAS_POOL_TEMPLATE_H
#define ASAS_POOL_TEMPLATE_H

#include "asas/core/conn_pool.h"
#include "asas/core/sys_alloc.h"
#include "asas/core/compiler.h"
#include "asas/core/macro.h"
#include "asas/core/asas_kerror.h"



#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


static inline size_t get_optimal_capacity(size_t node_size, size_t capacity) {
    size_t pageSize = get_os_page_size();
    size_t max_capacity = ASAS_SIZE_MAX_SAFE(pageSize - 1) / node_size;

    if(UNLIKELY(capacity > max_capacity)) return 0;

    size_t init_bytes = node_size * capacity;
    size_t bytes_allocated = (init_bytes + pageSize - 1) & ~(pageSize - 1);

    return bytes_allocated / node_size;
}

/*
 * MACRO: ASAS_DEFINE_POOL
 * Purpose: Generates 'init' and 'free' functions for memory pools to avoid code duplication.
 *
 * CRITICAL WARNING: Do NOT mess with the struct names passed to POOL_TYPE and NODE_TYPE.
 * The macro relies on exact name concatenation to build function names (e.g., init_connPool_t).
 * Any alteration or mismatch in struct names will instantly break the compilation.
 */
#define ASAS_DEFINE_POOL(POOL_TYPE, NODE_TYPE, POOL_NAME_STR) \
\
POOL_TYPE* init_##POOL_TYPE(size_t capacity) { \
    if (UNLIKELY(capacity == 0 )) { \
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::init_" POOL_NAME_STR "] Invalid capacity: cannot be zero.", NULL); \
    } \
    size_t optimal_capacity = get_optimal_capacity(sizeof(NODE_TYPE), capacity); \
    if (UNLIKELY(optimal_capacity == 0)) { \
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS, "[ASAS::init_" POOL_NAME_STR "] Capacity overflow.", NULL); \
    } \
    POOL_TYPE *pool = (POOL_TYPE *) malloc(sizeof(POOL_TYPE)); \
    if (UNLIKELY(pool == NULL)) { \
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_ALLOC_FAIL, "[ASAS::init_" POOL_NAME_STR "] Fatal: malloc failed.", NULL); \
    } \
    pool->pool_array = (NODE_TYPE *) asasPoolInit(sizeof(NODE_TYPE), optimal_capacity); \
    if (UNLIKELY(pool->pool_array == NULL)) { \
        free(pool); \
        return NULL; \
    } \
    pool->free_head = pool->pool_array; \
    pool->available_count = optimal_capacity; \
    pool->capacity = optimal_capacity; \
    pool->warning_threshold = optimal_capacity >> ASAS_WARN_SHIFT; \
    pool->status_flags = 0; \
    for (size_t i = 0; i < optimal_capacity - 1; i++) { \
        pool->pool_array[i].next = &pool->pool_array[i + 1]; \
    } \
    pool->pool_array[optimal_capacity - 1].next = NULL; \
    return pool; \
} \
\
void free_##POOL_TYPE(POOL_TYPE *pool) { \
    if (pool == NULL) return; \
    if (UNLIKELY(pool->available_count != pool->capacity)) { \
        ASAS_SET_ERR_VOID(ASAS_ERR_INVALID_ARGS, \
        "[ASAS::FreePool] CRITICAL LEAK: Attempted to free pool while nodes are still active!"); \
        return; \
    } \
    if (pool->pool_array != NULL) { \
        size_t total_size = 0; \
        total_size = ASAS_TOTAL_SIZE(sizeof(NODE_TYPE), pool->capacity, &total_size); \
        asasPoolFree((NODE_TYPE*)pool->pool_array, total_size); \
    } \
    free(pool); \
}
#endif
