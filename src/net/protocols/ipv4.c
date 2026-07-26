#include "net/protocols/ipv4.h"
#include "net/protocols/checksum.h"

#include <string.h>
#include <stdint.h>
#include <sys/types.h>
#include "compiler.h"
#include "asas_kerror.h"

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

    header->saddr = htonl(params->saddr);
    header->daddr = htonl(params->daddr);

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

int asas_ipv4_rcv(const uint8_t* buf, size_t buflen, IPv4_t *ip) {

    if (UNLIKELY(buflen < 20)) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_PACKET_TOO_SHORT, "ASAS:: PACKET IS SHORT [DROP PACKET]", ASAS_ERR_PACKET_TOO_SHORT);
    }

    uint8_t vhl = buf[0];
    uint8_t version = (vhl >> 4) & 0x0F;
    uint8_t ihl = vhl & 0x0F;

    size_t header_len = ihl * 4;

    if (UNLIKELY(version != 4)) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_IP_NOT_V4, "ASAS:: IP IS NOT V4", ASAS_ERR_IP_NOT_V4);
    }

    if (UNLIKELY(header_len < 20 || header_len > buflen)) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_MALFORMED_HEADER, "ASAS:: size of packet spoofing", ASAS_ERR_MALFORMED_HEADER);
    }

    if (UNLIKELY(checksum(buf, header_len) != 0)) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_BAD_CHECKSUM, "ASAS:: The data is corrupted or has been tampered with in transit", ASAS_ERR_BAD_CHECKSUM);
    }

#if defined(__linux__) || defined(__gnu_linux__)
    const struct iphdr *ip_hdr = (const struct iphdr *)buf;

    ip->tos      = ip_hdr->tos;
    ip->tot_len  = ntohs(ip_hdr->tot_len);
    ip->id       = ntohs(ip_hdr->id);
    ip->frag_off = ntohs(ip_hdr->frag_off);
    ip->ttl      = ip_hdr->ttl;
    ip->protocol = ip_hdr->protocol;
    ip->saddr    =  ntohl(ip_hdr->saddr);
    ip->daddr    =  ntohl(ip_hdr->daddr);

#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__)
    const struct ip *ip_bsd = (const struct ip *)buf;

    ip->tos      = ip_bsd->ip_tos;
    ip->tot_len  = ntohs(ip_bsd->ip_len);
    ip->id       = ntohs(ip_bsd->ip_id);
    ip->frag_off = ntohs(ip_bsd->ip_off);
    ip->ttl      = ip_bsd->ip_ttl;
    ip->protocol = ip_bsd->ip_p;
    ip->saddr    = ntohl(ip_bsd->ip_src.s_addr);
    ip->daddr    = ntohl(ip_bsd->ip_dst.s_addr);
#endif

    if (UNLIKELY(ip->tot_len > buflen)) {
        ASAS_SET_ERR_AND_RETURN(ASAS_ERR_LENGTH_MISMATCH, "ASAS:: The ideal length for the gears exceeds the permissible limit.", ASAS_ERR_LENGTH_MISMATCH);
    }

    return 0;
}
