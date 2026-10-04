#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>
#include "asas/net/socket.h"
#include "asas/kerror.h"

static int sock_option(int fd, int option) {
    int value = -1;
    socklen_t len = sizeof(value);
    assert(getsockopt(fd, SOL_SOCKET, option, &value, &len) == 0);
    return value;
}

static int is_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    assert(flags >= 0);
    return (flags & O_NONBLOCK) != 0;
}

static void free_list(socket_t *list) {
    while (list != NULL) {
        socket_t *next = list->next;
        close(list->fd);
        free(list);
        list = next;
    }
}

// One TCP and one UDP port on loopback (port "0" lets the OS pick a free one)
static void test_tcp_and_udp(void) {
    printf("Running test_tcp_and_udp...\n");
    char ip[] = "127.0.0.1";
    port_t udp = { "0", UDP, NULL };
    port_t tcp = { "0", TCP, &udp };
    ip_config_t ip_cfg = { ip, IPV4 };
    config_t cfg = { &tcp, &ip_cfg, 0 };

    socket_t *list = init_socket(&cfg);
    assert(list != NULL);

    // The list keeps the order of the port list
    assert(list->flags == TCP);
    assert(sock_option(list->fd, SO_TYPE) == SOCK_STREAM);
    assert(sock_option(list->fd, SO_ACCEPTCONN) == 1); // TCP is listening
    assert(is_nonblocking(list->fd));

    socket_t *second = list->next;
    assert(second != NULL);
    assert(second->flags == UDP);
    assert(sock_option(second->fd, SO_TYPE) == SOCK_DGRAM);
    assert(sock_option(second->fd, SO_ACCEPTCONN) == 0); // UDP is only bound
    assert(is_nonblocking(second->fd));
    assert(second->next == NULL);

    free_list(list);
}

// Wildcard address, any family
static void test_any_ip(void) {
    printf("Running test_any_ip...\n");
    port_t tcp = { "0", TCP, NULL };
    ip_config_t ip_cfg = { NULL, IPANY };
    config_t cfg = { &tcp, &ip_cfg, 0 };

    socket_t *list = init_socket(&cfg);
    assert(list != NULL);
    assert(list->flags == TCP);
    assert(sock_option(list->fd, SO_ACCEPTCONN) == 1);

    free_list(list);
}

// Invalid configuration is refused with ASAS_ERR_INVALID_ARGS
static void test_invalid_config(void) {
    printf("Running test_invalid_config...\n");
    char ip[] = "127.0.0.1";
    port_t tcp = { "0", TCP, NULL };

    asas_last_kerror = ASAS_SUCCESS;
    assert(init_socket(NULL) == NULL);
    assert(asas_last_kerror == ASAS_ERR_INVALID_ARGS);

    config_t no_ip = { &tcp, NULL, 0 };
    asas_last_kerror = ASAS_SUCCESS;
    assert(init_socket(&no_ip) == NULL);
    assert(asas_last_kerror == ASAS_ERR_INVALID_ARGS);

    ip_config_t no_family = { ip, 0 };
    config_t cfg = { &tcp, &no_family, 0 };
    asas_last_kerror = ASAS_SUCCESS;
    assert(init_socket(&cfg) == NULL);
    assert(asas_last_kerror == ASAS_ERR_INVALID_ARGS);
}

// A port that cannot be set up is skipped; with no other port the list is empty
static void test_bad_port_is_skipped(void) {
    printf("Running test_bad_port_is_skipped...\n");
    char ip[] = "127.0.0.1";
    port_t bad = { "not-a-port", TCP, NULL };
    ip_config_t ip_cfg = { ip, IPV4 };
    config_t cfg = { &bad, &ip_cfg, 0 };

    assert(init_socket(&cfg) == NULL);
}

int main(void) {
    printf("Starting socket test...\n");
    test_tcp_and_udp();
    test_any_ip();
    test_invalid_config();
    test_bad_port_is_skipped();
    printf("SUCCESS: Socket tests passed.\n");
    return 0;
}
