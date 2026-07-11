#include "net/protocols/ipv4.h"
#include <string.h>

static inline uint32_t ip_to_uint32(const char *ip) {
    uint32_t val=0;
    uint32_t res=0;
    int shift=0;
    while (*ip) {
        if (*ip != '.') {
            val = (val * 10) + (*ip - '0');
        } else {
            res |= (val << shift);
            shift+=8;
            val=0;
        }
        ip++;
    }
    res |= (val << shift);
    return res;
}

#if defined(__linux__)
void build_ipv4_header(struct iphdr *header, IPv4_t *params, uint16_t payload_len) {
    memset(header, 0, sizeof(*header));

    header->ihl = sizeof(struct iphdr) / 4;
    header->daddr = ip_to_uint32(params->daddr);
    header->saddr = ip_to_uint32(params->saddr);
    header->ttl = params->ttl;
    header->frag_off = htons(params->frag_off);
    header->id = htons(params->id);
    header->tos = params->tos;
    header->tot_len = htons(sizeof(struct iphdr) + payload_len);
    header->protocol = params->protocol;
    header->version = IPVERSION;

    header->check=0;
    header->check=check((const void*)header , header->ihl * 4);
}

#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__BSD__)
void build_ipv4_header_bsd(struct ip *header, IPv4_t *params, uint16_t payload_len) {
    memset(header, 0, sizeof(*header));
    header->ip_hl = sizeof(struct ip) / 4;
    header->ip_v=4;
    header->ip_tos = params->tos;
    header->ip_len = sizeof(struct ip) + payload_len;
    header->ip_id = htons(params->id);
    header->ip_off = htons(params->frag_off);
    header->ip_ttl = params->ttl;
    header->ip_p = params->protocol;
    header->ip_src.s_addr = ip_to_uint32(params->saddr);
    header->ip_dst.s_addr = ip_to_uint32(params->daddr);

    header->ip_sum=0;
    header->ip_sum=checksum((const void*)header,header->ip_hl * 4);
}
#elif defined(_WIN32) || defined(_WIN64)
 // I'll write it later.
#endif

unsigned short checksum(const void*buff, int len) {
    const uint8_t*ptr=(const uint8_t*)buff;
    uint64_t sum=0;

#if defined(__x86_64__)
    uint64_t block=0;
    while(len >= 8){
        block = *((const uint64_t*)ptr);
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
        block = *((const uint64_t*)ptr);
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
        block = *((const uint32_t*)ptr);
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
    uint16_t*rem_ptr=(uint16_t*)ptr;
    while(len>1){
        sum+=*rem_ptr++;
        len-=2;
    }
    if(len==1){
        uint16_t oddbyte=0;
        *((uint8_t*)&oddbyte) = *(const uint8_t*)rem_ptr;
        sum+=oddbyte;
    }
    sum = (sum & 0xffffffff) + (sum >> 32);
    sum = (sum & 0xffff) + (sum >> 16);
    sum = (sum & 0xffff) + (sum >> 16);
    return (unsigned short)~sum;
}
