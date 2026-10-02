#include <stdio.h>
#include <assert.h>
#include "asas/event/epoll.h"

void test_null_engine() {
    printf("Running test_null_engine...\n");
    assert(asas_control(NULL, ASAS_CTL_ADD, 0, 0, NULL) == -1);
    assert(asas_wait(NULL, 0, NULL) == -1);
    printf("Passed.\n");
}

void test_invalid_fd() {
    printf("Running test_invalid_fd...\n");
    AsasEpollEngine *engine = asas_create(10);
    assert(asas_control(engine, ASAS_CTL_ADD, -1, 0, NULL) == -1);
    asas_destroy(engine);
    printf("Passed.\n");
}

int main() {
    test_null_engine();
    test_invalid_fd();
    return 0;
}
