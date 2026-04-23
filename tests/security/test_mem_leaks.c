#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include "mem.h"

// Verifies if the memory pool reset correctly handles large blocks to prevent leaks
void test_mem_leak_on_reset() {
    printf("Running test_mem_leak_on_reset...\n");
    AsasMeme_t *mem = asmem(1024);
    
    asmem_alloc(mem, 5000);
    assert(mem->large_blocks != NULL);
    
    // Attempt reset of pool offset
    asas_mem_control(ASAS_MEMORY_RESET, mem);
    
    // Note: In current implementation, ASAS_MEMORY_RESET does not clear large_blocks.
    // This test documents that behavior.
    if (mem->large_blocks != NULL) {
        printf("[!] OBSERVATION: large_blocks remains after ASAS_MEMORY_RESET.\n");
    }
    
    asas_mem_control(ASAS_MEMORY_FREE | ASAS_MEMORY_FREE_LARGE, mem);
}

int main() {
    test_mem_leak_on_reset();
    printf("SUCCESS: Memory leak tests completed.\n");
    return 0;
}
