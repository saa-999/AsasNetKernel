#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include "asas/mm/net_buf.h"

/*
 * Overflow nodes are separate OS mappings. They must be released by the flags
 * that are documented to release them, and must stay alive across a plain
 * ASAS_MEM_RESET (which only rewinds the bump pointer).
 */

// Fills the arena, then forces two allocations onto the overflow list
static asas_arena_t *make_arena_with_large_nodes(void) {
    asas_arena_t *arena = asas_arena_create(1024);
    assert(arena != NULL);
    assert(asas_arena_alloc(arena, 1000) != NULL);
    assert(asas_arena_alloc(arena, 100) != NULL);
    assert(asas_arena_alloc(arena, 200) != NULL);
    assert(arena->large_list != NULL);
    assert(arena->large_list->next != NULL);
    return arena;
}

static void test_reset_keeps_large_list(void) {
    printf("Running test_reset_keeps_large_list...\n");
    asas_arena_t *arena = make_arena_with_large_nodes();

    asas_arena_control(ASAS_MEM_RESET, arena);
    assert(arena->offset == 0);
    assert(arena->large_list != NULL);

    asas_arena_control(ASAS_MEM_FREE, arena);
}

static void test_reset_large_releases_large_list(void) {
    printf("Running test_reset_large_releases_large_list...\n");
    asas_arena_t *arena = make_arena_with_large_nodes();

    asas_arena_control(ASAS_MEM_RESET | ASAS_MEM_RESET_LARGE, arena);
    assert(arena->offset == 0);
    assert(arena->large_list == NULL);

    // The arena is reusable, including the overflow path
    assert(asas_arena_alloc(arena, 1000) != NULL);
    assert(asas_arena_alloc(arena, 100) != NULL);
    assert(arena->large_list != NULL);

    asas_arena_control(ASAS_MEM_FREE, arena);
}

static void test_free_large_keeps_main_block(void) {
    printf("Running test_free_large_keeps_main_block...\n");
    asas_arena_t *arena = make_arena_with_large_nodes();
    size_t used = arena->offset;

    asas_arena_control(ASAS_MEM_FREE_LARGE, arena);
    assert(arena->large_list == NULL);
    assert(arena->offset == used);

    asas_arena_control(ASAS_MEM_FREE, arena);
}

static void test_zero_large_clears_payloads(void) {
    printf("Running test_zero_large_clears_payloads...\n");
    asas_arena_t *arena = make_arena_with_large_nodes();

    for (asas_large_node_t *n = arena->large_list; n != NULL; n = n->next) {
        memset(n->payload, 0xAA, n->alloc_size);
    }
    asas_arena_control(ASAS_MEM_ZERO_LARGE, arena);
    for (asas_large_node_t *n = arena->large_list; n != NULL; n = n->next) {
        for (size_t i = 0; i < n->alloc_size; i++) {
            assert(n->payload[i] == 0);
        }
    }

    asas_arena_control(ASAS_MEM_FREE, arena);
}

int main(void) {
    printf("Testing overflow-node release on reset and free...\n");
    test_reset_keeps_large_list();
    test_reset_large_releases_large_list();
    test_free_large_keeps_main_block();
    test_zero_large_clears_payloads();
    printf("Large-node release tests passed!\n");
    return 0;
}
