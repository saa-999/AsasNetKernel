#include "asas/core/sys_alloc.h"
#include "asas/core/asas_kerror.h"
#include "asas/core/compiler.h"

#include <stddef.h>
#include <stdint.h>




size_t get_os_page_size(){
    static size_t cached_page_size=0;
    if(LIKELY(cached_page_size != 0)){
            return cached_page_size;
            }
#if defined(_WIN32) || defined(_WIN64)
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    cached_page_size = (size_t)sysInfo.dwPageSize;
#else
    long sizePage = sysconf(_SC_PAGESIZE);
    if (UNLIKELY(sizePage == -1)) {
    ASAS_SET_ERR_AND_RETURN(ASAS_ERR_OS_GET_SIZE_PAGE,
    "[sysconf] Failed to retrieve OS page size. Falling back to default: 4096 bytes", (size_t)4096);
    }
    cached_page_size = (size_t)sizePage;
#endif
    return cached_page_size;
}
/**
 * @brief Allocates anonymous memory directly from the OS (mmap/VirtualAlloc).
 * 
 * @note  This function validates (capacity * node_size) internally and 
 * returns ASAS_ERR_OVERFLOW on failure — the caller is not required 
 * to pre-validate, though doing so is still good defensive practice.
 * 
 */
void* asasPoolInit(size_t node_size, size_t capacity) {
    if (UNLIKELY(node_size == 0 || capacity == 0)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_INVALID_ARGS,
        "[ASAS::asasPoolInit] Invalid arguments: Zero size or capacity detected.", NULL);
    }
    size_t total_size = 0;
    total_size = ASAS_TOTAL_SIZE(node_size, capacity , &total_size);
    if(total_size == 0)  ASAS_SET_ERR_AND_RETURN(ASAS_ERR_OVERFLOW, 
    "[Pool Init]: Excessive allocation will lead to a memory overflow.", NULL);

#if defined(_WIN32) || defined(_WIN64)
    void *pool_init = VirtualAlloc(NULL,
                                   total_size,
                                   ASAS_WIN_ALLOC_FLAGS,
                                   ASAS_WIN_PROT_FLAGS);

    if (UNLIKELY(pool_init == NULL)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_OS_ALLOC_FAIL,
        "[VirtualAlloc] OS rejected memory allocation. System out of memory or invalid capacity.", NULL);
    }
    return pool_init;
#else
    void *pool_init = mmap(NULL,
                           total_size,
                           ASAS_MMAP_PORT_FLAGS,
                           ASAS_MMAP_FLAGS,
                           -1, 0);

    if (UNLIKELY(pool_init == MAP_FAILED)){
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_MMAP_FAILED,
        "[mmap] Fatal: OS rejected anonymous memory mapping. Out of memory or limits exceeded.", NULL);
    }
    return pool_init;
#endif
}
void asasPoolFree(void *ptr, size_t size){
    if(UNLIKELY(ptr == NULL || size == 0))return;
#if defined (_WIN32) || defined (_WIN64)
    if(UNLIKELY(VirtualFree(ptr,0,MEM_RELEASE) == 0)){
        ASAS_SET_ERR_VOID(ASAS_ERR_FREE_FAIL,
                          "[VirtualFree] Fatal: Failed to release Windows virtual memory page.");
    }


#else
    if(UNLIKELY(munmap(ptr, size) < 0)){
         ASAS_SET_ERR_VOID(ASAS_ERR_FREE_FAIL,
                          "[munmap] Fatal: Failed to unmap POSIX memory block.");
    }
#endif
}
