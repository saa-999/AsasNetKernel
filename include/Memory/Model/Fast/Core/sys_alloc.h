#ifndef SYS_ALLOC_H
#define SYS_ALLOC_H


#include <stddef.h>

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
    #define ASAS_WIN_ALLOC_FLAGS  (MEM_COMMIT | MEM_RESERVE)
    #define ASAS_WIN_PROT_FLAGS PAGE_READWRITE
#else
    #include <unistd.h>
    #include <sys/mman.h>
#endif

#if defined(ASAS_LEGACY_X86_64) && defined(__x86_64__)
    #define ASAS_MMAP_FLAGS (MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT | MAP_POPULATE)
    #define ASAS_MMAP_PORT_FLAGS (PROT_READ | PROT_WRITE)
#else
    #define ASAS_MMAP_FLAGS (MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE)
    #define ASAS_MMAP_PORT_FLAGS (PROT_READ | PROT_WRITE)
#endif

#if defined(__GNUC__) || defined(__clang__)
#define ASAS_TOTAL_SIZE(node_size, capacity, out) \
    ( __builtin_mul_overflow((node_size), (capacity), (out)) ? 0 : *(out) )
#else
#define ASAS_TOTAL_SIZE(node_size, capacity, out) \
    ( ((capacity) != 0 && (node_size) > (SIZE_MAX / (capacity))) \
      ? (*(out) = 0, (size_t)0) \
      : (*(out) = (node_size) * (capacity), *(out)) )
#endif

size_t get_os_page_size();
void* asasPoolInit(size_t node_size, size_t capacity);
void asasPoolFree(void*ptr,size_t size);
#endif
