#include "net/protocols/checksum.h"

#include <string.h>
#include <stdint.h>
/*
NOTE: This function is incomplete.
*/
unsigned short checksum(const void*buff, int len) {
    const uint8_t*ptr=(const uint8_t*)buff;
    uint64_t sum=0;

#if defined(__x86_64__)
    uint64_t block=0;
    while(len >= 8){
        memcpy(&block,ptr,8);
        __asm__ __volatile__(
            "addq %1, %0\n\t"
            "adcq $0, %0\n\t"
            :"+r"(sum)
            :"r"(block)
            :"cc"
        );
        ptr+=8;
        len-=8;
    }
#elif defined(__aarch64__)
    uint64_t block=0;
    while(len >= 8){
        memcpy(&block, ptr, 8);
        __asm__ __volatile__(
            "adds %0, %0, %1\n\t"
            "adcs %0, %0, xzr\n\t"
            :"+r"(sum)
            :"r"(block)
            :"cc"
        );
        ptr+=8;
        len-=8;
    }
#elif defined(__i386__)
    uint32_t block=0;
    uint32_t sum32=0;
    while(len >= 4){
        memcpy(&block, ptr, 4);
        __asm__ __volatile__(
            "addl %1, %0\n\t"
            "adcl $0, %0\n\t"
            :"+r"(sum32)
            :"r"(block)
            :"cc"
        );
        ptr+=4;
        len-=4;
    }
    sum+=sum32;
#endif
    uint16_t rem_val=0;
    while(len>1){
        memcpy(&rem_val,ptr,2);
        sum+=rem_val;
        ptr+=2;
        len-=2;
    }
    if(len==1){
        uint16_t oddbyte=0;
        *((uint8_t*)&oddbyte) = *ptr;
        sum+=oddbyte;
    }
    sum = (sum & 0xffffffff) + (sum >> 32);
    sum = (sum & 0xffff) + (sum >> 16);
    sum = (sum & 0xffff) + (sum >> 16);
    return (unsigned short)~sum;
}
