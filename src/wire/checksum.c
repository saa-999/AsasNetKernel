#include "net/protocols/utils/checksum.h"
#include "asas/core/compiler.h"

#include <stdint.h>
#include <assert.h>



unsigned short checksum(const void* ASAS_RESTRICT  buff, int len ){
	assert(((uintptr_t)buff % 16) == 0 && "Checksum buffer must be 16-byte aligned!");
 /*
 * CRITICAL: Expects 16-byte alignment for SIMD optimization.
 * Ensure Memory Allocator provides aligned buffers.
 */
   const uint32_t * ASAS_RESTRICT ptr = (const uint32_t*)ASAS_ASSUME_ALIGNED(buff,16);
   uint64_t sum=0;

   ASAS_PREFETCH(ptr,0,0);

   ASAS_UNROLL(4)
   while (__builtin_expect(len >= 16,1)) {
       sum+=ptr[0];
       sum+=ptr[1];
       sum+=ptr[2];
       sum+=ptr[3];
       ptr+=4;
       len-=16;
   }

   while (__builtin_expect(len >= 4 , 0)) {
    sum+=*ptr;
    ptr++;
    len-=4;
   }
   const uint8_t *restrict byte_ptr = (const uint8_t *)ptr;
   uint16_t rem_val=0;
   if(__builtin_expect(len >= 2, 0)){
       rem_val = (byte_ptr[1] << 8) | byte_ptr[0];
        sum += rem_val;
        byte_ptr += 2;
        len -= 2;
   }

   if (__builtin_expect(len == 1, 0)) {
        sum += *byte_ptr;
    }

    sum = (sum & 0xffffffff) + (sum >> 32);
    sum = (sum & 0xffffffff) + (sum >> 32);
    sum = (sum & 0xffff) + (sum >> 16);
    sum = (sum & 0xffff) + (sum >> 16);

    return (unsigned short)~sum;
}
