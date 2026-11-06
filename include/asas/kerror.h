#ifndef ASAS_KERROR_H
#define ASAS_KERROR_H

/*
 * =========================================================================================
 * @RESOLVED   : Thread Safety — applied ASAS_THREAD_LOCAL (2026-09-10)
 * @LOCATION   : asas_last_kerror, asas_last_kerror_msg, asas_last_os_error
 * @DESC       : Each thread now owns an isolated copy of these error variables via
 *               _Thread_local (C11) / __thread (GCC/Clang) / __declspec(thread) (MSVC).
 *               No synchronization required; no runtime overhead.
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


#if defined(_MSC_VER) && !defined(__clang__)
    #define ASAS_THREAD_LOCAL __declspec(thread)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L && !defined(__STDC_NO_THREADS__)
    #define ASAS_THREAD_LOCAL _Thread_local
#else
    #define ASAS_THREAD_LOCAL __thread
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern ASAS_THREAD_LOCAL int8_t asas_last_kerror;
extern ASAS_THREAD_LOCAL const char* asas_last_kerror_msg;
extern ASAS_THREAD_LOCAL int32_t asas_last_os_error;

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
    ASAS_ERR_OVERFLOW = -20,
    ASAS_ERR_BLOCKING_FAIL = -21,
    ASAS_ERR_ADRRINFO_FAIL = -22,
    ASAS_ERR_BIND_FAIL = -23,
    ASAS_ERR_LISTEN_FAIL = -24,
    ASAS_ERR_NOMEM = -25,
    ASAS_ERR_EPOLL_CTL_FAIL = -26,
    ASAS_ERR_WOULDBLOCK = -27,
    ASAS_ERR_ACCEPT_FAIL  = -28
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

#ifdef __cplusplus
}
#endif

#endif
