#include <string.h>
#include <stdint.h>

unsigned short checksum_c(const void* restrict buff, int len) {
    const uint8_t* restrict ptr=(const uint8_t*)buff;
    uint64_t sum=0;
    uint32_t block=0;
    while (__builtin_expect(len >= 4,1)) {
        memcpy(&block,ptr,4);
        sum+= block;
        ptr+=8;
        len-=8;
    }
    uint16_t rem_val=0;
    if(__builtin_expect(len >=1,0)){
        memcpy(&rem_val,ptr,2);
        sum+= rem_val;
        ptr+=2;
        len-=2;
    }
    if(__builtin_expect(len == 1, 0)){
        sum+= *ptr;
    }
    sum = (sum & 0xffffffff) + (sum >> 32);
    sum = (sum & 0xffffffff) + (sum >> 32);
    sum = (sum & 0xffff) + (sum >> 16);
    sum = (sum & 0xffff) + (sum >> 16);
    return (unsigned short)~sum;
}
