#include <stdio.h>
#include <sys/epoll.h>
#include "asas/event/epoll.h"

/*
 * asas_wait() copies events and data out of the OS buffer field by field, so
 * asas_event_t does not have to match struct epoll_event byte for byte (the OS
 * struct is packed on x86_64, asas_event_t is not). What must hold is that
 * every field the kernel reports fits into the matching asas_event_t field.
 */
int main(void) {
    struct epoll_event os;
    asas_event_t ev;

    printf("sizeof(asas_event_t): %zu\n", sizeof(asas_event_t));
    printf("sizeof(struct epoll_event): %zu\n", sizeof(struct epoll_event));

    if (sizeof(ev.events) < sizeof(os.events)) {
        printf("FAIL: asas_event_t.events is narrower than epoll_event.events\n");
        return 1;
    }
    if (sizeof(ev.data) < sizeof(os.data)) {
        printf("FAIL: asas_event_t.data is narrower than epoll_event.data\n");
        return 1;
    }
    printf("check_compatibility passed\n");
    return 0;
}
