#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include "asas/mm/net_buf.h"

// When the arena has no room left, the request is served from an overflow node
static void test_overflow_goes_to_large_list(void) {
    printf("Running test_overflow_goes_to_large_list...\n");
    asas_arena_t *arena = asas_arena_create(1024);
    assert(arena != NULL);

    // 1000 bytes round up to 1008, leaving 16 bytes
    assert(asas_arena_alloc(arena, 1000) != NULL);
    assert(arena->offset == 1008);

    // 100 bytes round up to 112, which does not fit in 16
    void *p = asas_arena_alloc(arena, 100);
    assert(p != NULL);
    assert(arena->large_list != NULL);
    assert(arena->large_list->payload == p);
    assert(arena->large_list->alloc_size == 112);
    assert(arena->offset == 1008); // the main block is untouched

    asas_arena_control(ASAS_MEM_FREE, arena);
}

// A request that exactly fills the remaining room stays in the arena
static void test_exact_fit_stays_in_arena(void) {
    printf("Running test_exact_fit_stays_in_arena...\n");
    asas_arena_t *arena = asas_arena_create(1024);
    assert(arena != NULL);

    assert(asas_arena_alloc(arena, 1008) != NULL);
    assert(arena->offset == 1008);

    assert(asas_arena_alloc(arena, 16) != NULL); // 16 == 1024 - 1008
    assert(arena->offset == 1024);
    assert(arena->large_list == NULL);

    // The arena is now completely full: even one byte overflows
    void *p = asas_arena_alloc(arena, 1);
    assert(p != NULL);
    assert(arena->large_list != NULL);
    assert(arena->offset == 1024);

    asas_arena_control(ASAS_MEM_FREE, arena);
}

// Overflow nodes are inserted at the head of the list
static void test_large_list_order(void) {
    printf("Running test_large_list_order...\n");
    asas_arena_t *arena = asas_arena_create(1024);
    assert(arena != NULL);

    void *first = asas_arena_alloc(arena, 2000);
    void *second = asas_arena_alloc(arena, 3000);
    assert(first != NULL && second != NULL && first != second);

    assert(arena->large_list != NULL);
    assert(arena->large_list->payload == second);
    assert(arena->large_list->next != NULL);
    assert(arena->large_list->next->payload == first);
    assert(arena->large_list->next->next == NULL);

    asas_arena_control(ASAS_MEM_FREE, arena);
}

int main(void) {
    test_overflow_goes_to_large_list();
    test_exact_fit_stays_in_arena();
    test_large_list_order();
    printf("SUCCESS: Arena exhaustion edge case tests passed.\n");
    return 0;
}
