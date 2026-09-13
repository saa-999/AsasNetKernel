#include "asas/core/net_buf.h"
#include "asas/core/sys_alloc.h"
#include "asas/core/asas_kerror.h"
#include "asas/core/compiler.h"
#include "asas/core/macro.h"

#include <string.h>
#include <stdint.h>
#include <stdlib.h>


asas_arena_t* asas_arena_create(size_t initial_capacity){
    if(UNLIKELY(initial_capacity == 0 ||
                initial_capacity > ASAS_SIZE_MAX_SAFE(sizeof(asas_arena_t)))){
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,"[Asas::asas_arena_create] Check your argument", NULL);
    }
    size_t total_size = sizeof(asas_arena_t) + initial_capacity;
    asas_arena_t* arena = (asas_arena_t*)asasPoolInit(1, total_size);
    if(arena == NULL)return NULL;
    arena->capacity = initial_capacity;
    arena->offset = 0;
    arena->large_list =NULL;
    arena->block_start = (uint8_t*)(1 + arena);
    return arena;
}
void* asas_arena_alloc(asas_arena_t *arena, size_t size){
    if (UNLIKELY(size == 0 || size > ASAS_MAX_ALLOC_FROM_ARENA)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_EXCEEDS_MAX_ALLOC, "[Asas::asas_arena_alloc] Requested allocation size exceeds the maximum safe limit (ASAS_MAX_ALLOC_FROM_ARENA).",NULL);
    }
     size_t aligned_size = ASAS_ALIGN_MEMORY(size);

     if(UNLIKELY(aligned_size > arena->capacity - arena->offset)){
       size_t total_large_size = sizeof(asas_large_node_t) + aligned_size;
      asas_large_node_t* large_node = (asas_large_node_t*)asasPoolInit(1 , total_large_size);

      if(large_node == NULL)return NULL;

      large_node->alloc_size = aligned_size;
      large_node->payload = (uint8_t*)(1 + large_node);
      large_node->next = arena->large_list;
      arena->large_list = large_node;

      return (void*)large_node->payload;
     }

     uint8_t *allocated_memory = arena->block_start + arena->offset;
     arena->offset += aligned_size;

     return (void*)allocated_memory;

}

void asas_arena_control(uint32_t flags, asas_arena_t *arena) {
    if (arena == NULL) return;

    if (flags & ASAS_MEM_ZERO) {
        if (arena->offset > 0) {
            memset(arena->block_start, 0, arena->offset);
        }
    }
    
    if (flags & ASAS_MEM_ZERO_LARGE) {
        asas_large_node_t* current = arena->large_list;
        while(current != NULL) {
            memset(current->payload, 0, current->alloc_size);
            current = current->next;
        }
    }

    if (flags & ASAS_MEM_RESET) {
        arena->offset = 0;
    }

    if ((flags & ASAS_MEM_RESET_LARGE) || (flags & ASAS_MEM_FREE_LARGE) || (flags & ASAS_MEM_FREE)) {
        asas_large_node_t* current = arena->large_list;
        while(current != NULL){
            asas_large_node_t* next = current->next;
            size_t total_size = sizeof(asas_large_node_t) + current->alloc_size;
            asasPoolFree((void*)current ,total_size);
            current = next;

        }
        arena->large_list = NULL;
    }

    if (flags & ASAS_MEM_FREE) {
        size_t total_size = sizeof(asas_arena_t) + arena->capacity;
        asasPoolFree((void*)arena, total_size);
        /* arena is now freed — caller's pointer is dangling.
         * Return immediately; no further arena access is safe. */
        return;
    }
}
