#ifndef _NET_H
#define _NET_H



/*
      This file specializes in building three-way 
     communication networks for the client and 
     linking him to the website on the Django framework 
     that supports encryption in another coil.

     
*/




// Standard library includes for networking functionalities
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

#include <pthread.h>  // for connection handling django server 

// Enable POSIX extensions for getaddrinfo and other functions
#define _POSIX_C_SOURCE 200809L
// Buffer sizes for receiving and sending data
#define RECV_BUFFER_SIZE 8192
#define SEND_BUFFER_SIZE 8192

#define MAX_CLIENTS 1000 // Maximum number of simultaneous clients




/**
 * Macro to handle errors based on the _exit flag.
 * If _exit is 1, the program will exit on error.
 * If _exit is 0, the program will continue on error.
 * Parameters:
 *  opt: The option or return value to check.
 * msg: The error message to display.
 * err: The error condition to compare against.
 * _exit: Flag to determine whether to exit or continue on error.
 * Returns: None.
 */
#define HANDLE_ERROR(opt , msg , err , _exit) do{\
    if((_exit) == 1){\
    if((opt) == (err)){\
        perror((msg));\
        exit(EXIT_FAILURE);\
    }\
}else if ((_exit) == 0)\
{\
    if((opt) == (err)){\
        perror((msg));\
        continue;\
    }\
}\
}\while(0)


// struct to DJnago server IP and port
struct django_server_info {
    char *ip;
    int port;
};
// struct to hold client and django server fds
struct multi_client_info {
    int client_fd;
    int django_fd;
    struct django_server_info *django_server; // Pointer to Django server info
};



/**
 * Function to initialize a TCP server socket.
 * Parameters:
 * port: The port number to bind the server socket.
 *  backlog: The maximum length of the queue of pending connections.
 * Returns: The file descriptor of the server socket on success, -1 on failure.
 */
int init_server_socket(int port, int backlog) {
    int server_fd;
    int opt = 1;

    /* Initialize hints structure */
    struct addrinfo hints, *res , *p;
    memset(&hints, 0, sizeof(hints));
    /*
    
        Set up the hints structure for getaddrinfo to specify
            the desired socket properties.
    */
    hints.ai_family = AF_UNSPEC; // IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM; // TCP
    hints.ai_flags = AI_PASSIVE; // For wildcard IP address
    hints.ai_protocol = 0; // Any protocol
    hints.ai_canonname = NULL;
    hints.ai_addr = NULL;
    hints.ai_next = NULL;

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

    // Return the server socket file descriptor
    return server_fd;
}
// Function to set a socket to non-blocking mode
// Returns 0 on success, -1 on failure
int set_socket_nonblocking(int fd){
    int flags ;
    flags = fcntl(fd , F_GETFL , 0);
    HANDLE_ERROR(flags , "fcntl F_GETFL" , -1 , 0);
    flags |= O_NONBLOCK;
    HANDLE_ERROR(fcntl(fd , F_SETFL , flags) , "fcntl F_SETFL" , -1 , 0);
    return 0;
}





/**
 * Function to accept a new client connection on a server socket.
 * Parameters:
 * socket_fd: The file descriptor of the server socket.
 * Returns: The file descriptor of the accepted client socket on success, -1 on failure.
 */
int init_client_socket(int socket_fd){
    int new_socket_fd;
    struct storage server_addr;
    socklen_t addr_len = sizeof(server_addr);
    new_socket_fd = accept(socket_fd , (struct sockaddr *)&server_addr , &addr_len);
    HANDLE_ERROR(new_socket_fd , "accept" , -1 , 0);
    return new_socket_fd;
}


/**
 * Function to handle connection to Django server.
 * Parameters:
 * django_server: Pointer to struct containing Django server IP and port.
 * Returns: The file descriptor of the connected Django socket on success, -1 on failure.
 */
int handle_django_connection(struct django_server_info *django_server ){

    int django_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in django_addr;
    django_addr.sin_family = AF_INET;
    django_addr.sin_port = htons(django_server->port); // Convert port to network byte order
    django_addr.sin_addr.s_addr = inet_addr(django_server->ip); // Convert IP string to binary form

    if (connect(django_sock, (struct sockaddr *)&django_addr, sizeof(django_addr)) < 0) {
        perror("Django Connection Failed");
        close(django_sock);
        return -1;
    }
    return django_sock; // Return connected socket descriptor
}









// Manage multiple client connections using select()
// This function monitors multiple sockets for incoming data
// and handles them accordingly.
void manage_multiple_clients(int server_fd){

    // File descriptor sets for select()
    fd_set read_fds;
    fd_set temp_fds;
    int max_fd;
    struct timeval timeout;
    int new_socket_fd;
    int activity;



    // Initialize the master file descriptor set
    FD_ZERO(&read_fds);
    FD_ZERO(&temp_fds);
    FD_SET(server_fd , &read_fds); // Add server_fd to the set
    max_fd = server_fd; // Initialize max_fd with server_fd

    // Main loop to monitor sockets for activity
    while(1){
        temp_fds = read_fds; // Copy the master set to a temporary set
        timeout.tv_sec = 5; 
        timeout.tv_usec = 0; 
        // Wait for activity on any socket
        activity = select(max_fd + 1 , &temp_fds , NULL , NULL , &timeout);
        if(activity < 0){
            perror("select error");
            continue;
        }
        if(activity == 0){
            continue;
        }

        // Check each socket for activity
        for(int i = 0 ; i <= max_fd ; i++){
            if(FD_ISSET(i , &temp_fds)){
                if(i == server_fd){
                    // New incoming connection
                    new_socket_fd = init_client_socket(server_fd);
                    FD_SET(new_socket_fd , &read_fds); // Add new socket to the set
                    if(new_socket_fd > max_fd){
                        max_fd = new_socket_fd; // Update max_fd if needed
                    }
                }
            }
        }
    }
    close(server_fd);
}



    
// Function to free multi_client_info struct
void free_multi_client_info(struct multi_client_info *info){
    if(info){
        if(info->client_fd >= 0){
            close(info->client_fd);
        }
        if(info->django_fd >= 0){
            close(info->django_fd);
        }
        free(info);
    }
}

#endif /* _NET_H */