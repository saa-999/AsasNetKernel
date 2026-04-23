#ifndef MEM_H
#define MEM_H

/**
 * ASAS Memory Management System (Memory Pool)
 * Optimized for small/medium allocations with a fallback linked list for large blocks.
 */

#include <stdlib.h>
#include <stdint.h>
#include <string.h>

// Pool Configuration Constants
#define ASAS_MAX_ALLOC_FROM_POOL 4095      // Max size for standard pool allocation
#define ASAS_DEFAULT_POOL_SIZE (16 * 1024) // Default pool size (16 KB)
#define ASAS_POOL_ALIGNMENT 16             // Memory alignment boundary
#define ASAS_ALIGN_MEMORY(size) (((size) + ASAS_POOL_ALIGNMENT - 1) & ~(ASAS_POOL_ALIGNMENT - 1))



// Node for large memory allocations that exceed pool limits
typedef struct AsasPoolLarge {
    struct AsasPoolLarge *next; 
    size_t size;
    uint8_t *data;
} __attribute__((aligned(ASAS_POOL_ALIGNMENT))) AsasPoolLarge_t; // Structure for large memory blocks with proper alignment








// Main memory pool structure
typedef struct AsasMeme {
    size_t capacity; 
    size_t size;                   // Current offset in the pool
    uint8_t *data;
    AsasPoolLarge_t *large_blocks; // Linked list for large allocations

} __attribute__((aligned(ASAS_POOL_ALIGNMENT))) AsasMeme_t; // Memory pool structure with proper alignment







/**
 * @brief Initializes a new memory pool.
 * @param initial_capacity The starting capacity of the main pool.
 * @return Pointer to the allocated pool, or NULL on failure.
 */
AsasMeme_t* asmem(size_t initial_capacity);


/**
 * @brief Resets the pool offset for fast reuse (does NOT zero out memory).
 */
void as_mem_re(AsasMeme_t* mem);




/**
 * @brief Resets the pool offset and zeroes out the memory block (memset to 0).
 */
void as_mem_rm(AsasMeme_t* mem);






/**
 * @brief Frees the main pool and all attached large blocks.
 */
void as_mem_free(AsasMeme_t* mem);





/**
 * @brief Allocates memory. Uses the pool if possible, otherwise allocates a new large block.
 * @param size Requested allocation size.
 * @return Pointer to the allocated memory, or NULL on failure.
 */
void* asmem_alloc(AsasMeme_t* mem, size_t size);

#endif // MEM_H