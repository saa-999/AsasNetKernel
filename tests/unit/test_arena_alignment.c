#include <stdio.h>
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include "asas/mm/net_buf.h"

/*
 * Every block the arena hands out must satisfy ASAS_ARENA_ALIGNMENT (16 bytes),
 * whatever the requested size, and whether it comes from the bump area or from
 * an overflow node.
 */
int main(void) {
    printf("Testing arena alignment...\n");

    asas_arena_t *arena = asas_arena_create(1024);
    assert(arena != NULL);
    assert(((uintptr_t)arena % ASAS_ARENA_ALIGNMENT) == 0);
    assert(((uintptr_t)arena->block_start % ASAS_ARENA_ALIGNMENT) == 0);

    const size_t sizes[] = {1, 17, 32, 3, 15, 16, 31};
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        void *p = asas_arena_alloc(arena, sizes[i]);
        printf("size %2zu -> %p\n", sizes[i], p);
        assert(p != NULL);
        assert(((uintptr_t)p % ASAS_ARENA_ALIGNMENT) == 0);
    }
    assert(arena->large_list == NULL);

    // Does not fit in the remaining room, so it is served from an overflow node
    void *big = asas_arena_alloc(arena, 4000);
    assert(big != NULL);
    assert(arena->large_list != NULL);
    assert(((uintptr_t)big % ASAS_ARENA_ALIGNMENT) == 0);

    asas_arena_control(ASAS_MEM_FREE, arena);

    printf("Arena alignment test passed!\n");
    return 0;
}
