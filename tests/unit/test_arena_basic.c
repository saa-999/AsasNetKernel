#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include "asas/mm/net_buf.h"
#include "asas/kerror.h"

// Standard allocation: 16-byte alignment, back-to-back blocks, reset reuses the memory
static void test_basic_flow(void) {
    printf("Running test_basic_flow...\n");
    asas_arena_t *arena = asas_arena_create(1024);
    assert(arena != NULL);
    assert(arena->capacity == 1024);
    assert(arena->offset == 0);
    assert(arena->large_list == NULL);

    void *p1 = asas_arena_alloc(arena, 10);
    assert(p1 != NULL);
    assert(((uintptr_t)p1 % ASAS_ARENA_ALIGNMENT) == 0);

    // 10 bytes round up to one 16-byte block, so the next block follows directly
    void *p2 = asas_arena_alloc(arena, 10);
    assert(p2 == (uint8_t *)p1 + 16);
    assert(arena->offset == 32);

    // ASAS_MEM_RESET rewinds the bump pointer; the same memory is handed out again
    asas_arena_control(ASAS_MEM_RESET, arena);
    assert(arena->offset == 0);
    assert(asas_arena_alloc(arena, 10) == p1);

    asas_arena_control(ASAS_MEM_FREE, arena);
}

// Bad arguments are refused with the documented error and leave the arena unchanged
static void test_invalid_arguments(void) {
    printf("Running test_invalid_arguments...\n");

    asas_last_kerror = ASAS_SUCCESS;
    assert(asas_arena_create(0) == NULL);
    assert(asas_last_kerror == ASAS_ERR_INVALID_ARGS);

    asas_arena_t *arena = asas_arena_create(1024);
    assert(arena != NULL);

    asas_last_kerror = ASAS_SUCCESS;
    assert(asas_arena_alloc(arena, 0) == NULL);
    assert(asas_last_kerror == ASAS_ERR_EXCEEDS_MAX_ALLOC);

    asas_last_kerror = ASAS_SUCCESS;
    assert(asas_arena_alloc(arena, ASAS_MAX_ALLOC_FROM_ARENA + 1) == NULL);
    assert(asas_last_kerror == ASAS_ERR_EXCEEDS_MAX_ALLOC);
    assert(arena->offset == 0);
    assert(arena->large_list == NULL);

    // The largest allowed request is served; it does not fit in 1024 bytes,
    // so it comes from an overflow node.
    assert(asas_arena_alloc(arena, ASAS_MAX_ALLOC_FROM_ARENA) != NULL);
    assert(arena->large_list != NULL);

    asas_arena_control(ASAS_MEM_FREE, arena);
    asas_arena_control(ASAS_MEM_FREE, NULL); // a NULL arena is ignored
}

// ASAS_MEM_ZERO clears the used bytes but does not rewind the bump pointer
static void test_zero_flag(void) {
    printf("Running test_zero_flag...\n");
    asas_arena_t *arena = asas_arena_create(1024);
    assert(arena != NULL);

    uint8_t *p = asas_arena_alloc(arena, 64);
    assert(p != NULL);
    memset(p, 0xAA, 64);

    asas_arena_control(ASAS_MEM_ZERO, arena);
    for (int i = 0; i < 64; i++) {
        assert(p[i] == 0);
    }
    assert(arena->offset == 64);

    asas_arena_control(ASAS_MEM_FREE, arena);
}

int main(void) {
    test_basic_flow();
    test_invalid_arguments();
    test_zero_flag();
    printf("SUCCESS: Arena basic tests passed.\n");
    return 0;
}
