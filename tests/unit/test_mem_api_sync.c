#include <stdio.h>
#include <assert.h>
#include "mem.h"

/**
 * Verification test for FIX-01: API Sync
 * This test confirms that the header include/mem.h is synchronized with src/mem.c
 * and that we can call asas_mem_control successfully.
 */
int main() {
    printf("Testing Memory API Sync...\n");
    
    AsasMeme_t *mem = asmem(1024);
    assert(mem != NULL);
    
    // Call the new control API
    asas_mem_control(ASAS_MEMORY_RESET, mem);
    assert(mem->size == 0);
    
    // Cleanup
    asas_mem_control(ASAS_MEMORY_FREE, mem);
    
    printf("Memory API Sync test passed!\n");
    return 0;
}
