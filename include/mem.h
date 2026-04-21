#ifndef MEM_H
#define MEM_H

#include <stdlib.h>
#include <stdint.h>


typedef struct AsasMeme{
 size_t capacity;
 size_t size;
 uint8_t *data;
}AsasMeme_t;


AsasMeme_t* asmem(size_t initial_capacity);
/**
 * @brief Resets the memory structure but does not free just set mem->size = 0 dont memset data to 0 because we want to keep the data for future use and avoid unnecessary memset calls which can be costly in terms of performance.
 * @param mem Pointer to the AsasMeme_t structure to reset.
 */
void as_mem_re(AsasMeme_t*mem);
/**
 * @brief does not free all date struct just do memset to the size variable and set size to 0 so we can reuse the data without reallocating memory and avoid unnecessary free and malloc calls which can be costly in terms of performance.
 * @param mem Pointer to the AsasMeme_t structure to reset.
 */
void as_mem_rm(AsasMeme_t*mem);
/**
 * @brief Frees the memory allocated for the AsasMeme_t structure and its data.
 * @param mem Pointer to the AsasMeme_t structure to free.
 */
void as_mem_free(AsasMeme_t*mem);
/**
 * @brief Allocates memory for the AsasMeme_t structure and its data.
    * @param mem Pointer to the AsasMeme_t structure to allocate memory for.
    * @param size The size of memory to allocate for the data.
    * @return void* Pointer to the allocated memory, or NULL on failure.
 */
void* asmem_alloc(AsasMeme_t*mem,size_t size);


#endif /* MEM_H */