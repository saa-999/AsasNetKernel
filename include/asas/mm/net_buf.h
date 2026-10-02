#ifndef ASAS_HTTP_ARENA_H
#define ASAS_HTTP_ARENA_H

/**
 * ASAS Memory Management System (Arena Allocator)
 * Optimized for small/medium transient allocations with a fallback linked list for large blocks.
 * Dedicated to HTTP request processing.
 */

#include <stdlib.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


#define ASAS_MAX_ALLOC_FROM_ARENA 4095      // Max size for standard arena allocation
#define ASAS_DEFAULT_ARENA_SIZE (16 * 1024) // Default arena size (16 KB)
#define ASAS_ARENA_ALIGNMENT 16             // Memory alignment boundary
#define ASAS_ALIGN_MEMORY(size) (((size) + ASAS_ARENA_ALIGNMENT - 1) & ~(ASAS_ARENA_ALIGNMENT - 1))

#define ASAS_MEM_FREE          0x001
#define ASAS_MEM_FREE_LARGE    0x002
#define ASAS_MEM_RESET         0x004
#define ASAS_MEM_RESET_LARGE   0x008
#define ASAS_MEM_ZERO          0x010
#define ASAS_MEM_ZERO_LARGE    0x020

// Node for large memory allocations that exceed arena limits
typedef struct asas_large_node {
    struct asas_large_node *next;
    size_t alloc_size;
    uint8_t *payload;
} __attribute__((aligned(ASAS_ARENA_ALIGNMENT))) asas_large_node_t;


// Main memory arena structure (Bump Allocator Context)
typedef struct asas_arena {
    size_t offset;// Current offset in the arena (Bump Pointer)
    size_t capacity;
    uint8_t *block_start;            // Pointer to the start of the memory block
    asas_large_node_t *large_list;   // Linked list for oversized allocations
} __attribute__((aligned(ASAS_ARENA_ALIGNMENT))) asas_arena_t;



/**
 * @brief Initializes a new memory arena context.
 * @param initial_capacity The starting capacity of the main arena.
 * @return Pointer to the allocated arena, or NULL on failure.
 */
asas_arena_t* asas_arena_create(size_t initial_capacity);

/**
 * @brief Allocates memory using the bump pointer, falling back to a large node if necessary.
 * @param arena The target arena context.
 * @param size Requested allocation size.
 * @return Pointer to the allocated memory, or NULL on failure.
 */
void* asas_arena_alloc(asas_arena_t *arena, size_t size);

/**
 * @brief Modifies the arena state using bitmask flags.
 * @param flags A bitmask representing the desired memory operations (erase, reset, or zero).
 * @param arena The arena context on which the operation will be performed.
 * @warning When ASAS_MEM_FREE is set, the arena is freed and the pointer becomes
 *          dangling. The caller MUST NOT use the arena pointer after this call.
 *          ASAS_MEM_FREE is processed last as a terminal operation.
 */
void asas_arena_control(uint32_t flags, asas_arena_t *arena);

#ifdef __cplusplus
}
#endif

#endif /* ASAS_HTTP_ARENA_H */
