#ifndef  MACRO_H
#define  MACRO_H

#define MTU 1516
#define ASAS_IPV4_STR_LEN 16
/**
 * @brief Computes a safe upper bound to prevent addition-based integer overflows.
 * 
 * @param num The margin or offset (e.g., alignment padding) that will be added later.
 * 
 * @warning 
 * - The argument 'num' MUST exactly match the offset used in the subsequent mathematical operation.
 * - This macro ONLY mitigates addition overflows. It does NOT handle or protect against 
 *   multiplication overflows. Separate division-based checks are required for multiplication.
 */
#if defined (__x86_64__) || defined (__aarch64__)
#define ASAS_SIZE_MAX_SAFE(num) (SIZE_MAX - (num))
#elif defined (__i386__) || defined (__arm__)
#define ASAS_SIZE_MAX_SAFE(num) (SIZE_MAX - (num))
#else
#define ASAS_SIZE_MAX_SAFE(num) (SIZE_MAX - (num))
#endif
#if defined (__x86_64__) || defined (__aarch64__)
#define ASAS_SIZE_MAX_SAFE(num) (SIZE_MAX - (num))
#elif defined (__i386__) || defined (__arm__)
#define ASAS_SIZE_MAX_SAFE(num) (SIZE_MAX - (num))
#else
#define ASAS_SIZE_MAX_SAFE(num) (SIZE_MAX - (num))
#endif
#if defined (_MSC_VER) && !defined (__clang__) && !defined (__GNUC__)
    #define ASAS_RESTRICT __restrict
#else
    #define ASAS_RESTRICT restrict
#endif



#endif
