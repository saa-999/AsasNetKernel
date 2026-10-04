#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include <sys/epoll.h>
#include "asas/event/epoll.h"

// Tests the full lifecycle of an epoll engine: creation, control, wait, and destruction
void test_epoll_lifecycle() {
    printf("Running test_epoll_lifecycle...\n");
    AsasEngine_t *engine = asas_create(10);
    assert(engine != NULL);
    
    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        return;
    }
    
    // Add pipe read end to epoll
    int res = asas_control(engine, ASAS_CTL_ADD, pipefd[0], ASAS_POLLIN, NULL);
    assert(res == 0);
    
    // Write data to pipe to trigger a POLLIN event
    if (write(pipefd[1], "A", 1) != 1) {
        perror("write");
    }
    
    asas_event_t events[10];
    int n = asas_wait(engine, 100, events, 10);
    assert(n == 1);
    assert(events[0].events & ASAS_POLLIN);
    
    asas_destroy(engine);
    close(pipefd[0]);
    close(pipefd[1]);
}

int main() {
    test_epoll_lifecycle();
    printf("SUCCESS: Epoll basic tests passed.\n");
    return 0;
}
