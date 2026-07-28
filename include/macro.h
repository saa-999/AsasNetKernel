#ifndef  MACRO_H
#define  MACRO_H





#if defined (_MSC_VER) && !defined (__clang__) && !defined (__GNUC__)
    #define ASAS_RESTRICT __restrict
#else
    #define ASAS_RESTRICT restrict
#endif



#endif
