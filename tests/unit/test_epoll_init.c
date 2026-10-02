#include <stdio.h>
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include "asas/event/epoll.h"

void test_epoll_init_success() {
    printf("Running test_epoll_init_success...\n");
    AsasEpollEngine *engine = asas_create(10);
    assert(engine != NULL);
    
    // We can't access epoll_fd directly as it's opaque, 
    // but we can check if it exists by destroying it without crash.
    asas_destroy(engine);
    printf("Passed.\n");
}

void test_epoll_init_invalid_params() {
    printf("Running test_epoll_init_invalid_params...\n");
    AsasEpollEngine *engine = asas_create(0);
    assert(engine == NULL);
    
    engine = asas_create(-1);
    assert(engine == NULL);
    printf("Passed.\n");
}

int main() {
    test_epoll_init_success();
    test_epoll_init_invalid_params();
    return 0;
}
