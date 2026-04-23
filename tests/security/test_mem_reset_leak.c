#include <stdio.h>
#include <assert.h>
#include "mem.h"

/**
 * Verification test for FIX-02: Large Blocks Leak on Pool Reset
 * This test confirms that ASAS_MEMORY_RESET correctly frees large blocks.
 */
int main() {
    printf("Testing Large Blocks Leak on Pool Reset...\n");
    
    AsasMeme_t *mem = asmem(1024);
    assert(mem != NULL);
    
    // Allocate a large block
    void *large = asmem_alloc(mem, 5000);
    assert(large != NULL);
    assert(mem->large_blocks != NULL);
    
    // Call reset
    printf("Calling ASAS_MEMORY_RESET...\n");
    asas_mem_control(ASAS_MEMORY_RESET, mem);
    
    // Verify large_blocks is NULL
    if (mem->large_blocks == NULL) {
        printf("FIX CONFIRMED: large_blocks is NULL after reset.\n");
    } else {
        printf("FIX FAILED: large_blocks is NOT NULL after reset.\n");
        assert(mem->large_blocks == NULL);
    }
    
    // Cleanup
    asas_mem_control(ASAS_MEMORY_FREE, mem);
    
    printf("Large Blocks Leak test passed!\n");
    return 0;
}
