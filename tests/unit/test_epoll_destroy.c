#include <stdio.h>
#include <assert.h>
#include "asas/event/epoll.h"

void test_epoll_destroy_null() {
    printf("Running test_epoll_destroy_null...\n");
    asas_destroy(NULL); // Should not crash
    printf("Passed.\n");
}

int main() {
    test_epoll_destroy_null();
    return 0;
}
