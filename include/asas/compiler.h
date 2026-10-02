#ifndef  COMPILER_H
#define  COMPILER_H

#if defined(_MSC_VER)
    #define PACK_BEGIN __pragma(pack(push, 1))
    #define PACK_END   __pragma(pack(pop))
    #define PACKED_ATTR 
#elif defined(__clang__) || defined(__GNUC__)
    #define PACK_BEGIN _Pragma("pack(push, 1)")
    #define PACK_END   _Pragma("pack(pop)")
    #define PACKED_ATTR __attribute__((packed))
#else
    #error "Compiler not supported for strict memory packing. Data corruption risk!"
#endif





#if defined (__clang__) || defined (__GNUC__)
    #define LIKELY(x)   __builtin_expect(!!(x), 1)
    #define UNLIKELY(x) __builtin_expect(!!(x), 0)
    #define ASAS_ASSUME_ALIGNED(ptr , align) \
        __builtin_assume_aligned((ptr),(align))
    #define ASAS_PREFETCH(addr , rw , loc) \
        __builtin_prefetch((addr) , (rw) , (loc))
#else
    #define LIKELY(x)   (x)
    #define UNLIKELY(x) (x)
    #define ASAS_ASSUME_ALIGNED(ptr, align) (ptr)
    #define ASAS_PREFETCH(addr, rw, loc)
#endif

#define ASAS_PRAGMA(x) _Pragma(#x)

#if defined (__clang__)
    #define ASAS_UNROLL(n) ASAS_PRAGMA(unroll n)

#elif defined (__GNUC__) && (__GNUC__ >= 8)
      #define ASAS_UNROLL(n) ASAS_PRAGMA(GCC unroll n)
#else

#define ASAS_UNROLL(n)

#endif


#endif
