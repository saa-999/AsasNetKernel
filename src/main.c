#include <stdlib.h>
#include <stdio.h>

size_t as_pagesize ;

int main() {
    as_pagesize = sysconf(_SC_PAGESIZE);
    
    return 0;
}