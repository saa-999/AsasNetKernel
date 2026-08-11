#ifndef IPV4_H
#define IPV4_H
#include "macro.h"

#include <stdint.h>
#include <stddef.h>
#include "compiler.h"

PACK_BEGIN
typedef struct {
    uint8_t  version_ihl;   
    uint8_t  tos;           
    uint16_t tot_len;       
    uint16_t id;            
    uint16_t frag_off;      
    uint8_t  ttl;           
    uint8_t  protocol;      
    uint16_t check;         
    uint32_t saddr;         
    uint32_t daddr;         
} PACKED_ATTR asas_ipv4_hdr_t;
PACK_END





typedef struct IPv4 {
    uint8_t  tos;
    uint16_t tot_len;
    uint16_t frag_off;
    uint8_t  ttl;
    uint8_t  protocol;
    uint32_t   saddr;
    uint32_t   daddr;
    uint16_t id;
} IPv4_t;


typedef struct {
    char chars[3] ;
    uint8_t len;
}asas_ip_lut_entry_t;
   
    void build_ipv4_header(asas_ipv4_hdr_t *header,
        IPv4_t *params,
        uint16_t payload_len);

int asas_ipv4_rcv(const uint8_t* buf, size_t buflen, IPv4_t *ip);

extern const asas_ip_lut_entry_t asas_ip_lut[256];
/*
 * NOTE: The @param buf must point to a memory block of at least 16 bytes to prevent a buffer overflow.
 *
 * It is strictly recommended to use the ASAS_IPV4_STR_LEN macro for memory allocation.
 */
static inline char * append_uint8_lut(char * ASAS_RESTRICT buf , uint8_t len){
    const asas_ip_lut_entry_t *entry = &asas_ip_lut[len];

    buf[0] = entry->chars[0];
    buf[1] = entry->chars[1];
    buf[2] = entry->chars[2];

    return buf + entry->len;
}

static inline void uint32_to_ip_str(uint32_t ip , char * ASAS_RESTRICT buf){
    char * ASAS_RESTRICT ptr = buf;

    ptr = append_uint8_lut(ptr, (ip >> 24) & 0xFF);
    *ptr++ = '.';

    ptr = append_uint8_lut(ptr, (ip >> 16) & 0xFF);
    *ptr++ = '.';

    ptr = append_uint8_lut(ptr, (ip >> 8) & 0xFF);
    *ptr++ = '.';

    ptr = append_uint8_lut(ptr , ip & 0xFF);
    *ptr= '\0';


}
/*
 *NOTE: It is very important to arrange the outputs of this function in network byte order using the `htonl` function.
 * */
static inline uint32_t ip_to_uint32(const char *ip) {
    uint32_t val=0;
    uint32_t res=0;
    int octets=0;
    while(*ip){
        if(*ip >= '0' && *ip <= '9'){
            val = (val * 10) + (*ip - '0');
            if(UNLIKELY(val > 255)) return 0;
        }else if (*ip == '.') {
            if(UNLIKELY(octets >= 3))return 0;
            res = (res << 8) | val;
            val=0;
            octets++;
        }else{
            return 0;
        }
        ip++;
    }
    if(UNLIKELY( octets != 3)) return 0;
    res = (res << 8) | val;
    return res;
}
#endif
