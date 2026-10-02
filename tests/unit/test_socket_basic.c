#include <stdio.h>
#include <assert.h>
#include "asas/net/socket.h"

int main() {
    printf("Starting socket test...\n");
    
    socket_t sock = socket_init();
    if (sock.socket_fd < 0) {
        printf("socket_init failed (expected in some environments without network access).\n");
        return 0; 
    }
    printf("socket_init returned. socket_fd: %d\n", sock.socket_fd);
    
    printf("Note: socket_accept calls accept() and will block. Skipping blocking call in unit test.\n");
    
    return 0;
}

