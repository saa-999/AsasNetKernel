#include <stdio.h>
#include <assert.h>
#include <stdint.h>
#include "mem.h"

/**
 * Verification test for FIX-04: Alignment Macro
 * This test confirms that allocations satisfy the alignment requirement
 * defined by ASAS_POOL_ALIGNMENT (16 bytes).
 */
int main() {
    printf("Testing Memory Alignment...\n");
    
    AsasMeme_t *mem = asmem(1024);
    assert(mem != NULL);
    
    // Allocate blocks of various sizes
    void *p1 = asmem_alloc(mem, 1);
    void *p2 = asmem_alloc(mem, 17);
    void *p3 = asmem_alloc(mem, 32);
    void *p4 = asmem_alloc(mem, 3);
    
    printf("p1: %p\n", p1);
    printf("p2: %p\n", p2);
    printf("p3: %p\n", p3);
    printf("p4: %p\n", p4);
    
    assert(((uintptr_t)p1 % ASAS_POOL_ALIGNMENT) == 0);
    assert(((uintptr_t)p2 % ASAS_POOL_ALIGNMENT) == 0);
    assert(((uintptr_t)p3 % ASAS_POOL_ALIGNMENT) == 0);
    assert(((uintptr_t)p4 % ASAS_POOL_ALIGNMENT) == 0);
    
    // Cleanup
    asas_mem_control(ASAS_MEMORY_FREE, mem);
    
    printf("Memory Alignment test passed!\n");
    return 0;
}
