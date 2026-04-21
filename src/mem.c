#include "mem.h"
#include <string.h>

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
    return mem;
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
        if (mem->data) {
            free(mem->data);
        }
        free(mem);
    }
}

void* asmem_alloc(AsasMeme_t *mem, size_t size) {
    if (!mem) return NULL;
    
    if(mem->size + size > mem->capacity) return NULL;
 
    void *as_mem = &mem->data[mem->size];
     mem->size += size;

    return as_mem;
  
}
