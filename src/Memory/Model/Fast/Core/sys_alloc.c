#include "Memory/Model/Fast/Core/sys_alloc.h"


size_t get_os_page_size() {
#if defined(_WIN32) || defined(_WIN64)
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    return (size_t)sysInfo.dwPageSize;
#else
    long sizePage = sysconf(_SC_PAGESIZE);
    if (sizePage == -1) return (size_t)4096;
    return (size_t)sizePage;
#endif
}
/**
 * Allocates anonymous memory directly from the OS (mmap/VirtualAlloc).
 */
void* asasPoolInit(size_t node_size, size_t capacity) {
    if (node_size == 0 || capacity == 0) return NULL;

#if defined(_WIN32) || defined(_WIN64)
    void *pool_init = VirtualAlloc(NULL,
                                   node_size * capacity,
                                   ASAS_WIN_ALLOC_FLAGS,
                                   ASAS_WIN_PROT_FLAGS);

    if (pool_init == NULL) return NULL;
    return pool_init;
#else
    void *pool_init = mmap(NULL,
                           node_size * capacity,
                           ASAS_MMAP_PORT_FLAGS,
                           ASAS_MMAP_FLAGS,
                           -1, 0);

    if (pool_init == MAP_FAILED) return NULL;
    return pool_init;
#endif
}
