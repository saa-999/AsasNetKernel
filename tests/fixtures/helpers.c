#include "mem.h"
#include <stdlib.h>

// Provides a backward-compatible implementation of as_mem_free using the modern asas_mem_control API
void as_mem_free(AsasMeme_t* mem) {
    asas_mem_control(ASAS_MEMORY_FREE | ASAS_MEMORY_FREE_LARGE, mem);
}
