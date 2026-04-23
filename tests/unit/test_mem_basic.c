#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include "mem.h"

// Tests standard memory pool allocation and alignment logic
void test_mem_basic_flow() {
    printf("Running test_mem_basic_flow...\n");
    AsasMeme_t *mem = asmem(1024);
    assert(mem != NULL);
    
    // Allocate 10 bytes; expect 16-byte alignment
    void *p1 = asmem_alloc(mem, 10);
    assert(p1 != NULL);
    assert(((uintptr_t)p1 % 16) == 0);
    
    // Allocate another 10 bytes; expect it to follow the first allocation's 16-byte block
    void *p2 = asmem_alloc(mem, 10);
    assert(p2 == (uint8_t*)p1 + 16);
    
    // Reset pool offset
    asas_mem_control(ASAS_MEMORY_RESET, mem);
    assert(mem->size == 0);
    
    asas_mem_control(ASAS_MEMORY_FREE | ASAS_MEMORY_FREE_LARGE, mem);
}

// Tests that allocations exceeding ASAS_MAX_ALLOC_FROM_POOL use the large block linked list
void test_mem_large_blocks() {
    printf("Running test_mem_large_blocks...\n");
    AsasMeme_t *mem = asmem(1024);
    
    // 5000 bytes exceeds ASAS_MAX_ALLOC_FROM_POOL (4095)
    void *p = asmem_alloc(mem, 5000); 
    assert(p != NULL);
    assert(mem->large_blocks != NULL);
    assert(mem->large_blocks->data == p);
    assert(mem->size == 0); // Should not affect the main pool buffer
    
    asas_mem_control(ASAS_MEMORY_FREE | ASAS_MEMORY_FREE_LARGE, mem);
}

int main() {
    test_mem_basic_flow();
    test_mem_large_blocks();
    printf("SUCCESS: Memory basic tests passed.\n");
    return 0;
}
