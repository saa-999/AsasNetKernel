#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include "asas/event/epoll.h"

int main() {
    AsasEngine_t *engine = asas_create(10);
    assert(engine != NULL);

    int pipefd[2];
    assert(pipe(pipefd) == 0);

    assert(asas_control(engine, ASAS_CTL_ADD, pipefd[0], ASAS_POLLIN, NULL) == 0);

    write(pipefd[1], "A", 1);
    
    asas_event_t events[1];
    int n = asas_wait(engine, 100, events, 1);
    assert(n == 1);

    close(pipefd[0]);
    close(pipefd[1]);
    asas_destroy(engine);

    printf("FIX-03: test_epoll_wait_basic passed\n");
    return 0;
}
