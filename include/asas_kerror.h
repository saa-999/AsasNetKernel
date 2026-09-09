#ifndef ASAS_KERROR_H
#define ASAS_KERROR_H

/*
 * =========================================================================================
 * @TODO       : [CRITICAL ARCHITECTURE FIX REQUIRED] - Thread Safety
 * @LOCATION   : asas_last_kerror, asas_last_kerror_msg, asas_last_os_error
 * @ISSUE      : Race Condition in Global Error State
 * @DESC       : Kernel error variables are currently defined as global state. 
 *               In a multi-threaded network polling architecture (epoll/wepoll), 
 *               concurrent threads encountering errors will concurrently overwrite 
 *               these variables. This causes race conditions and returns entirely 
 *               invalid error contexts to upper layers.
 * @RESOLUTION : Refactor these variables to be thread-local immediately. 
 *               Use '_Thread_local' (C11 standard) or '__thread' (GCC/Clang extension) 
 *               to enforce strict thread-safe error isolation.
 * =========================================================================================
 */

#include <stdint.h>
#include <stddef.h>

#if defined (_WIN32) || defined (_WIN64)
    #define ASAS_GET_OS_ERR() (int32_t)GetLastError()
#else
    #include <errno.h>

    #define ASAS_GET_OS_ERR() (int32_t)(errno)

#endif


extern int8_t asas_last_kerror;
extern const char* asas_last_kerror_msg;
extern int32_t asas_last_os_error;

typedef enum {
    ASAS_SUCCESS = 0,
    ASAS_ERR_INVALID_ARGS = -1,
    ASAS_ERR_OS_ALLOC_FAIL = -2,
    ASAS_ERR_MMAP_FAILED = -3,
    ASAS_ERR_POOL_EMPTY = -4,
    ASAS_ERR_OS_GET_SIZE_PAGE = -5,
    ASAS_ERR_FREE_FAIL = -6,
    ASAS_ERR_ALLOC_FAIL = -7,
    ASAS_ERR_EPOLL_CREATE_FAIL = -8,
    ASAS_ERR_EPOL_FLAG_FAIL = -9,
    ASAS_ERR_EPOLL_WAIT_FAIL = -10,
    ASAS_ERR_POOL_RECOVERED = -11,
    ASAS_ERR_POOL_LOW = -12,
    ASAS_ERR_PACKET_TOO_SHORT =  -13,
    ASAS_ERR_IP_NOT_V4 = -14,
    ASAS_ERR_MALFORMED_HEADER = -15,
    ASAS_ERR_BAD_CHECKSUM = -16,
    ASAS_ERR_LENGTH_MISMATCH = -17,
    ASAS_ERR_EXCEEDS_MAX_ALLOC =  -18,
    ASAS_ERR_DOUBLE_FREE = -19,
    ASAS_ERR_OVERFLOW = -20
} asas_kerror_t;




#define ASAS_SET_ERR_AND_RETURN(err_code, custom_msg, return_val) \
    do { \
        asas_last_kerror = (int8_t)(err_code); \
        asas_last_kerror_msg = (custom_msg); \
        asas_last_os_error = ASAS_GET_OS_ERR(); \
        return (return_val); \
    } while (0)

#define ASAS_SET_ERR_VOID(err_code, custom_msg) \
    do { \
        asas_last_kerror = (int8_t)(err_code); \
        asas_last_kerror_msg = (custom_msg); \
        asas_last_os_error = ASAS_GET_OS_ERR(); \
        return; \
    } while (0)

    #define ASAS_SET_ERR_NON_RETURN(err_code, custom_msg) \
        do { \
            asas_last_kerror = (int8_t)(err_code); \
            asas_last_kerror_msg = (custom_msg); \
            asas_last_os_error = ASAS_GET_OS_ERR(); \
        } while (0)



static inline const char *asas_kstrerror(void){
    return (asas_last_kerror_msg != NULL) ? asas_last_kerror_msg : "Asas::No error or unknown error";
}
#endif
