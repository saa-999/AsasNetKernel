#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>
#include "asas/event/epoll.h"

void test_event_dispatch() {
    printf("Running test_event_dispatch...\n");
    AsasEngine_t *engine = asas_create(10);
    assert(engine != NULL);

    int pipefd[2];
    assert(pipe(pipefd) == 0);

    void *test_ptr = (void*)0xDEADBEEF;
    int res = asas_control(engine, ASAS_CTL_ADD, pipefd[0], ASAS_POLLIN, test_ptr);
    assert(res == 0);

    // Write to pipe to trigger event
    const char *msg = "ping";
    write(pipefd[1], msg, strlen(msg));

    asas_event_t events[10];
    int n = asas_wait(engine, 1000, events, 10);
    assert(n == 1);
    assert(events[0].events & ASAS_POLLIN);
    assert(events[0].data.ptr == test_ptr);

    close(pipefd[0]);
    close(pipefd[1]);
    asas_destroy(engine);
    printf("Passed.\n");
}

int main() {
    test_event_dispatch();
    return 0;
}
