#ifndef  MACRO_H
#define  MACRO_H

#define ASAS_IPV4_STR_LEN 16


#if defined (_MSC_VER) && !defined (__clang__) && !defined (__GNUC__)
    #define ASAS_RESTRICT __restrict
#else
    #define ASAS_RESTRICT restrict
#endif



#endif
