#include <stddef.h>
/*
 *  @Memory pool for communication management
 *
 * */
struct MemoryConnL {
    void *data;
    size_t max_size;
    size_t current_size;
};

struct MemoryConn {
    void *data;
    size_t max_size;
    size_t current_size;
    struct MemoryConnL *next;
};

typedef struct AsasMemoryPool {
    struct MemoryConnL MemoryL;
    struct MemoryConn Memory;
} AsasMemoryPool_t;
