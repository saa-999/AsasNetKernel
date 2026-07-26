#ifndef IPV4_H
#define IPV4_H
#include <stdint.h>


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



#if defined(__linux__)
    #include <netinet/ip.h>
    void build_ipv4_header(struct iphdr *header,
        IPv4_t *params,
        uint16_t payload_len);

#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__BSD__)
    #include <netinet/ip.h>
    void build_ipv4_header_bsd(struct ip *header,
        IPv4_t *params,
        uint16_t payload_len);

#elif defined(_WIN32) || defined(_WIN64)
    #include <winsock2.h>
#endif


#endif
