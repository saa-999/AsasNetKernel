#include "mem.h"

AsasMeme_t* asmem(size_t initial_capacity) {
    AsasMeme_t *mem = (AsasMeme_t *)malloc(sizeof(AsasMeme_t));
    if (!mem) return NULL;

    mem->data = (uint8_t *)malloc(sizeof(uint8_t) * initial_capacity);
    if (!mem->data) {
        free(mem);
        return NULL;
    }

    mem->capacity = initial_capacity;
    mem->size = 0;
    mem->large_blocks = NULL;

    return mem;
}

void* asmem_alloc(AsasMeme_t *mem, size_t size) {
    if (!mem) return NULL;
    

    // Check if the requested size exceeds the maximum allocation size or if it would exceed the pool's capacity
    if (size > ASAS_MAX_ALLOC_FROM_POOL || mem->size + size > mem->capacity) {
        AsasPoolLarge_t *large = (AsasPoolLarge_t *)malloc(sizeof(AsasPoolLarge_t));
        if (!large) return NULL;

        large->data = (uint8_t *)malloc(size);
        if (!large->data) {
            free(large);
            return NULL;
        }
        large->size = size;


        // Insert the new large block at the beginning of the linked list
        large->next = mem->large_blocks;
        mem->large_blocks = large;

        return large->data; 
    }
 

    // Allocate memory from the pool
    void *allocated_mem = &mem->data[mem->size];
    
    mem->size += size;
    mem->size = (mem->size + ASAS_POOL_ALIGNMENT - 1) & ~(ASAS_POOL_ALIGNMENT - 1);


    
    return allocated_mem;
}

void as_mem_re(AsasMeme_t *mem) {
    if (mem) {
        mem->size = 0;
    }
}

void as_mem_rm(AsasMeme_t *mem) {
    if (mem && mem->data) {
        memset(mem->data, 0, mem->capacity);
        mem->size = 0;
    }
}

void as_mem_free(AsasMeme_t *mem) {
    if (mem) {
        AsasPoolLarge_t *curr_large = mem->large_blocks;
        while (curr_large) {
            AsasPoolLarge_t *next_large = curr_large->next;
            if (curr_large->data) {
                free(curr_large->data);
            }
            free(curr_large);
            curr_large = next_large;
        }

        if (mem->data) {
            free(mem->data);
        }
        free(mem);
    }
}