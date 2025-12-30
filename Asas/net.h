#ifndef _NET_H
#define _NET_H
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/select.h>
#include <time.h>
#include <netdb.h>

// Enable POSIX extensions for getaddrinfo and other functions
#define _POSIX_C_SOURCE 200809L

// error handling macros
#define HANDLE_ERROR(opt , msg , err , _exit) do{\
    if((_exit) == 1){\
    if(opt == err){\
        perror(msg);\
        exit(EXIT_FAILURE);\
    }\
}else if ((_exit) == 0)\
{\
    if(opt == err){\
        perror(msg);\
        continue;\
    }\
}\
}\while(0)

// Function to initialize a TCP server socket
int init_server_socket(int port, int backlog) {
    int server_fd;
    int opt = 1;
    struct addrinfo hints, *res , *p;
    struct addrinfo hints, *res , *p;
    memset(&hints, 0, sizeof(hints));
    hints.ai_socktype = SOCK_STREAM; // TCP
    hints.ai_flags = AI_PASSIVE; // For wildcard IP address
    HANDLE_ERROR(getaddrinfo(NULL, , port, &hints, &res), "getaddrinfo", -1, 1);
    for(p = res ; p != NULL ; p = p->ai_next){
        server_fd = socket(p->ai_family , p->ai_socktype , p->ai_protocol);
        HANDLE_ERROR(server_fd , "socket" , -1 . 0);
        HANDLE_ERROR(setsockopt(server_fd , SOL_SOCKET , SO_REUSEADDR , &opt , sizeof(opt)) , "setsockopt" , -1 , 0);
        if(bind(server_fd , p->ai_addr , p->ai_addrlen) == 0){
            break;
        }
        close(server_fd);
    }
    if(p == NULL){
        return -1;
    }
    freeaddrinfo(res);
    HANDLE_ERROR(listen(server_fd , backlog) , "listen" , -1 , 0);
    return server_fd;
}


#endif /* _NET_H */