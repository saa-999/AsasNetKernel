#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include <sys/socket.h>
#include "asas/event/epoll.h"

int main() {
    AsasEngine_t *engine = asas_create(10);
    assert(engine != NULL);

    int sv[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);

    asas_event_t events[1];
    
    // Test .fd
    asas_data_t data_fd = {0};
    data_fd.fd = 42;
    assert(asas_control(engine, ASAS_CTL_ADD, sv[0], ASAS_POLLIN, data_fd.ptr) == 0);
    
    write(sv[1], "A", 1);
    int n = asas_wait(engine, 100, events, 1);
    assert(n == 1);
    assert(events[0].data.fd == 42);
    
    assert(asas_control(engine, ASAS_CTL_DEL, sv[0], 0, NULL) == 0);

    // Test .u32
    asas_data_t data_u32 = {0};
    data_u32.u32 = 0xDEADBEEF;
    assert(asas_control(engine, ASAS_CTL_ADD, sv[0], ASAS_POLLIN, data_u32.ptr) == 0);
    
    write(sv[1], "A", 1);
    n = asas_wait(engine, 100, events, 1);
    assert(n == 1);
    assert(events[0].data.u32 == 0xDEADBEEF);

    assert(asas_control(engine, ASAS_CTL_DEL, sv[0], 0, NULL) == 0);

    // Test .u64
    asas_data_t data_u64 = {0};
    data_u64.u64 = 0xCAFEBABE12345678ULL;
    assert(asas_control(engine, ASAS_CTL_ADD, sv[0], ASAS_POLLIN, data_u64.ptr) == 0);
    
    write(sv[1], "A", 1);
    n = asas_wait(engine, 100, events, 1);
    assert(n == 1);
    assert(events[0].data.u64 == 0xCAFEBABE12345678ULL);

    close(sv[0]);
    close(sv[1]);
    asas_destroy(engine);

    printf("FIX-01: test_epoll_data_copy passed\n");
    return 0;
}
