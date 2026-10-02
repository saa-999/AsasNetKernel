#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include "asas/event/epoll.h"

int main() {
    printf("Testing max_events validation...\n");

    // Call asas_create(0) → must return NULL
    assert(asas_create(0) == NULL);

    // Call asas_create(-1) → must return NULL
    assert(asas_create(-1) == NULL);

    // Call asas_create(65537) → must return NULL
    assert(asas_create(65537) == NULL);

    // Call asas_create(65536) → must succeed and return non-NULL
    AsasEpollEngine *e1 = asas_create(65536);
    assert(e1 != NULL);
    asas_destroy(e1);

    // Call asas_create(64) → must succeed (normal usage)
    AsasEpollEngine *e2 = asas_create(64);
    assert(e2 != NULL);
    asas_destroy(e2);

    printf("FIX-04: test_epoll_max_events passed\n");
    return 0;
}
