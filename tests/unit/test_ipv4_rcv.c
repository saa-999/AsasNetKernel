#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <arpa/inet.h>
#include "asas/net/protocols/ipv4.h"
#include "asas/net/checksum.h"
#include "asas/kerror.h"

#define PKT_LEN 32

// checksum() needs a 16-byte-aligned buffer
typedef struct {
    uint8_t bytes[PKT_LEN];
} __attribute__((aligned(16))) packet_t;

#define HDR(pkt) ((asas_ipv4_hdr_t *)(pkt)->bytes)

// Recomputes the header checksum after a field was changed
static void seal(packet_t *pkt) {
    HDR(pkt)->check = 0;
    HDR(pkt)->check = checksum(pkt->bytes, sizeof(asas_ipv4_hdr_t));
}

static void make_packet(packet_t *pkt, uint8_t tos, uint16_t payload_len) {
    IPv4_t params = {0};
    params.tos = tos;
    params.id = 7;
    params.frag_off = 0x4000;
    params.ttl = 64;
    params.protocol = 6;
    params.saddr = 0x0A000001;
    params.daddr = 0xC0A80102;

    memset(pkt, 0, sizeof(*pkt));
    build_ipv4_header(HDR(pkt), &params, payload_len);
    seal(pkt);
}

static void expect_error(packet_t *pkt, size_t len, int code) {
    IPv4_t out;
    asas_last_kerror = ASAS_SUCCESS;
    assert(asas_ipv4_rcv(pkt->bytes, len, &out) == code);
    assert(asas_last_kerror == code);
}

static void test_build_header(void) {
    printf("Running test_build_header...\n");
    packet_t pkt;
    make_packet(&pkt, 0, 12);

    assert(HDR(&pkt)->version_ihl == 0x45);
    assert(ntohs(HDR(&pkt)->tot_len) == PKT_LEN);
    assert(ntohl(HDR(&pkt)->saddr) == 0x0A000001);
    assert(ntohl(HDR(&pkt)->daddr) == 0xC0A80102);
    assert(HDR(&pkt)->ttl == 64);
    assert(HDR(&pkt)->protocol == 6);
}

// Any TOS value is legal, including 0, which is what ordinary traffic carries
static void test_valid_packets(void) {
    printf("Running test_valid_packets...\n");
    const uint8_t tos_values[] = {0, 8, 40, 255};

    for (size_t i = 0; i < sizeof(tos_values); i++) {
        packet_t pkt;
        IPv4_t out;
        make_packet(&pkt, tos_values[i], 12);

        assert(asas_ipv4_rcv(pkt.bytes, PKT_LEN, &out) == 0);
        assert(out.tos == tos_values[i]);
        assert(out.tot_len == PKT_LEN);
        assert(out.id == 7);
        assert(out.frag_off == 0x4000);
        assert(out.ttl == 64);
        assert(out.protocol == 6);
        assert(out.saddr == 0x0A000001);
        assert(out.daddr == 0xC0A80102);
    }
}

static void test_invalid_packets(void) {
    printf("Running test_invalid_packets...\n");
    packet_t pkt;

    // shorter than a minimal header
    make_packet(&pkt, 0, 12);
    expect_error(&pkt, sizeof(asas_ipv4_hdr_t) - 1, ASAS_ERR_PACKET_TOO_SHORT);

    // version 6
    make_packet(&pkt, 0, 12);
    pkt.bytes[0] = 0x65;
    seal(&pkt);
    expect_error(&pkt, PKT_LEN, ASAS_ERR_IP_NOT_V4);

    // header length field below the 20-byte minimum
    make_packet(&pkt, 0, 12);
    pkt.bytes[0] = 0x44;
    expect_error(&pkt, PKT_LEN, ASAS_ERR_MALFORMED_HEADER);

    // header length field larger than the buffer (15 * 4 = 60 > 32)
    make_packet(&pkt, 0, 12);
    pkt.bytes[0] = 0x4F;
    expect_error(&pkt, PKT_LEN, ASAS_ERR_MALFORMED_HEADER);

    // total length smaller than the header itself (TOS 40 on purpose: the
    // length check must not depend on the TOS byte)
    make_packet(&pkt, 40, 12);
    HDR(&pkt)->tot_len = htons(10);
    seal(&pkt);
    expect_error(&pkt, PKT_LEN, ASAS_ERR_MALFORMED_HEADER);

    // a field changed after the checksum was computed
    make_packet(&pkt, 0, 12);
    HDR(&pkt)->ttl ^= 1;
    expect_error(&pkt, PKT_LEN, ASAS_ERR_BAD_CHECKSUM);

    // total length larger than the buffer that was received
    make_packet(&pkt, 0, 100);
    expect_error(&pkt, PKT_LEN, ASAS_ERR_LENGTH_MISMATCH);
}

int main(void) {
    test_build_header();
    test_valid_packets();
    test_invalid_packets();
    printf("SUCCESS: IPv4 receive tests passed.\n");
    return 0;
}
