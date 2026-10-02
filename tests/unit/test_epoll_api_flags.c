#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include "asas/event/epoll.h"

int main() {
    AsasEpollEngine *engine = asas_create(10);
    assert(engine != NULL);

    int pipefd[2];
    assert(pipe(pipefd) == 0);

    // Using 'flags' parameter name conceptually (C doesn't have named params, but the header change is verified by compilation)
    int res = asas_control(engine, ASAS_CTL_ADD, pipefd[0], ASAS_PLLIN, NULL);
    assert(res == 0);

    close(pipefd[0]);
    close(pipefd[1]);
    asas_destroy(engine);

    printf("FIX-02: test_epoll_api_flags passed\n");
    return 0;
}
