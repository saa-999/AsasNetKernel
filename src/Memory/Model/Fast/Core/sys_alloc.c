#include "Memory/Model/Fast/Core/sys_alloc.h"
#include <stdio.h>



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
                                   ASAS_TOTAL_SIZE(node_size,capacity),
                                   ASAS_WIN_ALLOC_FLAGS,
                                   ASAS_WIN_PROT_FLAGS);

    if (pool_init == NULL) return NULL;
    return pool_init;
#else
    void *pool_init = mmap(NULL,
                           ASAS_TOTAL_SIZE(node_size,capacity),
                           ASAS_MMAP_PORT_FLAGS,
                           ASAS_MMAP_FLAGS,
                           -1, 0);

    if (pool_init == MAP_FAILED) return NULL;
    return pool_init;
#endif
}
void asasPoolFree(void *ptr, size_t size){
    if(ptr == NULL || size == 0)return;
#if defined (_WIN32) || defined (_WIN64)
    if(VirtualFree(ptr,0,MEM_RELEASE) == 0){
        fprintf(stderr, "[SYSTEM MEMORY] can't free Data Windows Error Code: %lu\n", GetLastError());
    }


#else
    if(munmap(ptr, size) < 0){
        perror("[SYSTEM MEMORY] can't free Data ");
    }
#endif
}
