#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "mem.h"

// Note: We don't include the .c file here, we will compile it together.

void test_asmem_creation() {
    printf("Testing asmem creation...\n");
    AsasMeme_t *mem = asmem(1024);
    assert(mem != NULL);
    assert(mem->capacity == 1024);
    assert(mem->size == 0);
    assert(mem->data != NULL);
    as_mem_free(mem);
    printf("Passed!\n");
}

void test_asmem_alloc() {
    printf("Testing asmem allocation...\n");
    AsasMeme_t *mem = asmem(100);
    
    void *p1 = asmem_alloc(mem, 40);
    assert(p1 != NULL);
    assert(mem->size == 40);
    
    void *p2 = asmem_alloc(mem, 50);
    assert(p2 != NULL);
    assert(mem->size == 90);
    assert((uint8_t*)p2 == (uint8_t*)p1 + 40);
    
    void *p3 = asmem_alloc(mem, 20); // Should fail as 90 + 20 > 100
    assert(p3 == NULL);
    assert(mem->size == 90);
    
    as_mem_free(mem);
    printf("Passed!\n");
}

void test_asmem_reset() {
    printf("Testing asmem reset...\n");
    AsasMeme_t *mem = asmem(100);
    char *str = (char*)asmem_alloc(mem, 10);
    strcpy(str, "hello");
    
    as_mem_re(mem);
    assert(mem->size == 0);
    assert(strcmp((char*)mem->data, "hello") == 0); // Data should remain
    
    as_mem_rm(mem);
    assert(mem->size == 0);
    // After as_mem_rm, data should be zeroed (at least the first byte for this check)
    assert(mem->data[0] == 0);
    
    as_mem_free(mem);
    printf("Passed!\n");
}

int main() {
    test_asmem_creation();
    test_asmem_alloc();
    test_asmem_reset();
    printf("All tests passed!\n");
    return 0;
}
