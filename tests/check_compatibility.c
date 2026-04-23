#include <stdio.h>
#include <sys/epoll.h>
#include "net/asas_epoll.h"

int main() {
    printf("sizeof(asas_event_t): %zu\n", sizeof(asas_event_t));
    printf("sizeof(struct epoll_event): %zu\n", sizeof(struct epoll_event));
    if (sizeof(asas_event_t) == sizeof(struct epoll_event)) {
        return 0;
    } else {
        return 1;
    }
}
