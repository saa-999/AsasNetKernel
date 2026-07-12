#include "net/protocols/ipv4.h"
#include "net/protocols/checksum.h"

#include <string.h>
#include <stdint.h>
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
        }else if (*ip == '.') {
            if(val > 255 || octets >= 3)return 0;
            res = (res << 8) | val;
            val=0;
            octets++;
        }else{
            return 0;
        }
        ip++;
    }
    if(val > 255 || octets != 3) return 0;
    res = (res << 8) | val;
    return res;
}

#if defined(__linux__)
void build_ipv4_header(struct iphdr *header, IPv4_t *params, uint16_t payload_len) {
    memset(header, 0, sizeof(*header));

    header->ihl = sizeof(struct iphdr) / 4;

    header->saddr = htonl(ip_to_uint32(params->saddr));
    header->daddr = htonl(ip_to_uint32(params->daddr));

    header->ttl = params->ttl;
    header->frag_off = htons(params->frag_off);
    header->id = htons(params->id);
    header->tos = params->tos;
    header->tot_len = htons(sizeof(struct iphdr) + payload_len);
    header->protocol = params->protocol;
    header->version = IPVERSION;

    header->check=0;
    header->check=checksum((const void*)header , header->ihl * 4);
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
    header->ip_src.s_addr = htonl(ip_to_uint32(params->saddr));
    header->ip_dst.s_addr = htonl(ip_to_uint32(params->daddr));

    header->ip_sum=0;
    header->ip_sum=checksum((const void*)header,header->ip_hl * 4);
}
#elif defined(_WIN32) || defined(_WIN64)
 // I'll write it later.
#endif
