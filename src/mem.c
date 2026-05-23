#include "mem.h"

AsasMeme_t* asmem(size_t initial_capacity) {
    AsasMeme_t *mem = (AsasMeme_t *)malloc(sizeof(AsasMeme_t));
    if (!mem) return NULL;

    // mem->data = (uint8_t *)malloc(sizeof(uint8_t) * initial_capacity);
    mem->capacity = ASAS_ALIGN_MEMORY(initial_capacity);
    // Allocate aligned memory for the pool data
    mem->data = (uint8_t *)aligned_alloc(ASAS_POOL_ALIGNMENT, mem->capacity); 
    
    if (!mem->data) {
        free(mem);
        return NULL;
    }

   // mem->capacity = initial_capacity;
    mem->size = 0;
    mem->large_blocks = NULL;

    return mem;
}

void* asmem_alloc(AsasMeme_t *mem, size_t size) {
    if (!mem) return NULL;
    

    // Check if the requested size exceeds the maximum allocation size or if it would exceed the pool's capacity
    if (size > ASAS_MAX_ALLOC_FROM_POOL || mem->size + size > mem->capacity) {
        /* 
             i rmove casting AsasPoolLarge_t *large = (AsasPoolLarge_t *)malloc(sizeof(AsasPoolLarge_t)); 
              because malloc already returns a pointer of the correct type, so the cast is unnecessary in C.

        */
        AsasPoolLarge_t *large = malloc(sizeof(AsasPoolLarge_t)); 
        if (!large) return NULL;
        
       
 
        //large->data = (uint8_t *)malloc(ASAS_ALIGN_MEMORY(size)); i rm this because we will allocate aligned memory directly for the data field
     

        // Allocate aligned memory for the large block data
        large->data = (uint8_t *)aligned_alloc(ASAS_POOL_ALIGNMENT, ASAS_ALIGN_MEMORY(size)); 
        

     
       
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
    // Ensure the size is aligned to the specified boundary
    mem->size = ASAS_ALIGN_MEMORY(mem->size); 


    
    return allocated_mem;
}





void asas_mem_control(int flags , AsasMeme_t *mem) {
    if (mem == NULL) {
        return; 
    }

    if (flags & ASAS_MEMORY_ZERO_LARGE) {
        AsasPoolLarge_t *current = mem->large_blocks;
        while (current) {
            memset(current->data, 0, current->size);
            current = current->next;
        }
    }

    if (flags & ASAS_MEMORY_ZERO) {
        if (mem->data) {
            memset(mem->data, 0, mem->capacity);
        }
    }

    if (flags & ASAS_MEMORY_FREE_LARGE) {
        AsasPoolLarge_t *current = mem->large_blocks;
        while (current) {
            AsasPoolLarge_t *next = current->next;
            free(current->data);
            free(current);
            current = next;
        }
        mem->large_blocks = NULL;
    } 
    else if (flags & ASAS_MEMORY_RESET_LARGE) {
        mem->large_blocks = NULL; 
    }

    if (flags & ASAS_MEMORY_RESET) {
        AsasPoolLarge_t *current = mem->large_blocks;
        while (current) {
            AsasPoolLarge_t *next = current->next;
            free(current->data);
            free(current);
            current = next;
        }
        mem->large_blocks = NULL;
        mem->size = 0;
    }

    if (flags & ASAS_MEMORY_FREE) {
        if (mem->data) {
            free(mem->data);
        }
        free(mem);
        return; 
    }
}
