#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include "mem.h"

// Tests the behavior of the memory pool when it is exhausted
void test_mem_exhaustion() {
    printf("Running test_mem_exhaustion...\n");
    size_t pool_size = 1024;
    AsasMeme_t *mem = asmem(pool_size);
    assert(mem != NULL);
    
    // Fill the majority of the pool (1000 bytes used)
    asmem_alloc(mem, 1000);
    
    // Attempt an allocation that would exceed the pool capacity (1000 + 100 > 1024)
    // This should automatically fall back to a large block allocation
    void *p = asmem_alloc(mem, 100);
    assert(p != NULL);
    assert(mem->large_blocks != NULL);
    assert(mem->large_blocks->data == p);
    
    asas_mem_control(ASAS_MEMORY_FREE | ASAS_MEMORY_FREE_LARGE, mem);
}

int main() {
    test_mem_exhaustion();
    printf("SUCCESS: Memory exhaustion edge case tests passed.\n");
    return 0;
}
