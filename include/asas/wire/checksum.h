#ifndef  CHECKSUM_H
#define CHECKSUM_H
#include "asas/core/macro.h"
/*
 * NOTE:The function assumes that `@param buf` points to a memory
 * location divisible by 16; if it is not, this will result
 * in a Segmentation Fault (SIGSEGV) or a Bus Error, so please exercise caution.
 *
 * TODO:(The function is still under testing.)
  */
unsigned short checksum(const void* ASAS_RESTRICT  buff, int len );

#endif
