#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include <sys/socket.h>
#include "asas/event/epoll.h"

void test_fd_management() {
    printf("Running test_fd_management...\n");
    AsasEpollEngine *engine = asas_create(10);
    assert(engine != NULL);

    int sv[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);

    // Add FD
    int res = asas_control(engine, ASAS_CTL_ADD, sv[0], ASAS_PLLIN, NULL);
    assert(res == 0);

    // Add same FD (should fail with EEXIST)
    res = asas_control(engine, ASAS_CTL_ADD, sv[0], ASAS_PLLIN, NULL);
    assert(res == -1);

    // Modify FD
    res = asas_control(engine, ASAS_CTL_MOD, sv[0], ASAS_POLLOUT, NULL);
    assert(res == 0);

    // Remove FD
    res = asas_control(engine, ASAS_CTL_DEL, sv[0], 0, NULL);
    assert(res == 0);

    // Remove unregistered FD (should fail with ENOENT)
    res = asas_control(engine, ASAS_CTL_DEL, sv[1], 0, NULL);
    assert(res == -1);

    close(sv[0]);
    close(sv[1]);
    asas_destroy(engine);
    printf("Passed.\n");
}

int main() {
    test_fd_management();
    return 0;
}
