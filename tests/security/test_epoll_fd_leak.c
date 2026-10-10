#include <stdio.h>
#include <assert.h>
#include <dirent.h>
#include "asas/event/epoll.h"

// Counts the entries of /proc/self/fd (including ".", ".." and the descriptor
// opendir() itself uses, which is the same on every call)
static int open_fds(void) {
    DIR *dir = opendir("/proc/self/fd");
    assert(dir != NULL);

    int count = 0;
    while (readdir(dir) != NULL) {
        count++;
    }
    closedir(dir);
    return count;
}

// asas_destroy must close the epoll descriptor that asas_create opened
int main(void) {
    printf("Testing epoll descriptor release...\n");

    int before = open_fds();
    for (int i = 0; i < 100; i++) {
        AsasEngine_t *engine = asas_create(8);
        assert(engine != NULL);
        asas_destroy(engine);
    }
    assert(open_fds() == before);

    printf("Epoll descriptor release test passed!\n");
    return 0;
}
