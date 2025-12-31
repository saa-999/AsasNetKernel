#include "net.h"


/* --- Implementation --- */

int init_server_socket(char *port, int backlog) {
    int server_fd;
    int opt = 1;
    struct addrinfo hints, *res, *p;

    // Configure socket preferences: IPv4/IPv6 agnostic, TCP Stream
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;    
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;    // Use wildcard IP (0.0.0.0 or ::)

    HANDLE_ERROR(getaddrinfo(NULL, port, &hints, &res), "getaddrinfo", -1, 1);

    // Iterate through results to bind to the first valid address
    for (p = res; p != NULL; p = p->ai_next) {
        server_fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        HANDLE_ERROR(server_fd, "socket", -1, 0);

        // Allow immediate reuse of the port after server restart
        HANDLE_ERROR(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)), "setsockopt", -1, 0);

        if (bind(server_fd, p->ai_addr, p->ai_addrlen) == 0) {
            break; // Successfully bound
        }
        close(server_fd);
    }

    if (p == NULL) {
        fprintf(stderr, "Failed to bind server socket\n");
        return -1;
    }

    freeaddrinfo(res);
    HANDLE_ERROR(listen(server_fd, backlog), "listen", -1, 0);

    return server_fd;
}

int set_socket_nonblocking(int fd) {
    int flags;
    flags = fcntl(fd, F_GETFL, 0);
    HANDLE_ERROR(flags, "fcntl F_GETFL", -1, 0);

    flags |= O_NONBLOCK;
    HANDLE_ERROR(fcntl(fd, F_SETFL, flags), "fcntl F_SETFL", -1, 0);
    
    return 0;
}

int init_client_socket(int socket_fd) {
    int new_socket_fd;
    struct sockaddr_storage client_addr;
    socklen_t addr_len = sizeof(client_addr);

    new_socket_fd = accept(socket_fd, (struct sockaddr *)&client_addr, &addr_len);
    HANDLE_ERROR(new_socket_fd, "accept", -1, 0);
    print_storage(&client_addr);
    set_socket_nonblocking(new_socket_fd);

    // Optional: Log the IP here using print_storage(&client_addr)
    return new_socket_fd;
}

int handle_django_connection(struct django_server_info *django_server) {
    int django_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (django_sock < 0) {
        perror("Socket creation failed");
        return -1;
    }

    struct sockaddr_in django_addr;
    memset(&django_addr, 0, sizeof(django_addr));
    django_addr.sin_family = AF_INET;
    django_addr.sin_port = htons(django_server->port);
    django_addr.sin_addr.s_addr = inet_addr(django_server->ip);

    if (connect(django_sock, (struct sockaddr *)&django_addr, sizeof(django_addr)) < 0) {
        perror("Django Connection Failed");
        close(django_sock);
        return -1;
    }
    return django_sock;
}

void print_storage(struct sockaddr_storage *addr) {
    char ip_str[INET6_ADDRSTRLEN];
    void *addr_ptr;

    // Handle both IPv4 and IPv6 structures
    if (addr->ss_family == AF_INET) {
        struct sockaddr_in *ipv4 = (struct sockaddr_in *)addr;
        addr_ptr = &(ipv4->sin_addr);
    } else {
        struct sockaddr_in6 *ipv6 = (struct sockaddr_in6 *)addr;
        addr_ptr = &(ipv6->sin6_addr);
    }

    inet_ntop(addr->ss_family, addr_ptr, ip_str, sizeof(ip_str));
    printf("Client IP: %s\n", ip_str);
}

void print_django_info(struct django_server_info *info) {
    printf("Django Backend -> IP: %s , Port: %d\n", info->ip, info->port);
}

void print_multi_client_info(struct multi_client_info *info) {
    printf("Session -> Client FD: %d <==> Django FD: %d\n", info->client_fd, info->django_fd);
}

void *logs_client_file(void *arg) {
    // Take ownership of the allocated memory
    struct multi_client_info *info = (struct multi_client_info *)arg;
    
    if (!info) pthread_exit(NULL);

    FILE *log_file = fopen("client_logs.txt", "a");
    if (!log_file) {
        perror("Failed to open log file");
        free(info);
        pthread_exit(NULL);
    }

    struct tm *tm_info;
    time_t now = time(NULL);
    tm_info = localtime(&now);

    fprintf(log_file, "[%02d:%02d:%02d] Connection: Client FD %d <-> Django FD %d\n", 
            tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec, 
            info->client_fd, info->django_fd);

    fclose(log_file);
    free(info); // Clean up heap memory passed from main thread
    pthread_exit(NULL);
}

void manage_multiple_clients(int server_fd) {
    fd_set read_fds;
    fd_set temp_fds;
    int max_fd;
    struct timeval timeout;
    int new_socket_fd;
    int activity;

    FD_ZERO(&read_fds);
    FD_SET(server_fd, &read_fds);
    max_fd = server_fd;

    printf("Server listening on FD %d. Waiting for connections...\n", server_fd);

    while (1) {
        // Reset temp_fds as select() modifies it
        temp_fds = read_fds;
        
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;

        activity = select(max_fd + 1, &temp_fds, NULL, NULL, &timeout);

        if (activity < 0 && errno != EINTR) {
            perror("Select error");
            continue;
        }
        if (activity == 0) {
            // Timeout occurred, loop again
            continue;
        }

        // Iterate through all file descriptors to check for activity
        for (int i = 0; i <= max_fd; i++) {
            if (FD_ISSET(i, &temp_fds)) {
                
                if (i == server_fd) {
                    // Case 1: New Incoming Connection
                    new_socket_fd = init_client_socket(server_fd);
                    if (new_socket_fd >= 0) {
                        FD_SET(new_socket_fd, &read_fds);
                        if (new_socket_fd > max_fd) {
                            max_fd = new_socket_fd;
                        }
                        printf("New connection accepted on FD: %d\n", new_socket_fd);
                    }
                } else {
                    // Case 2: Data from existing client (Forwarding logic goes here)
                    // TODO: Implement read() from client 'i' and write() to Django socket
                }
            }
        }
    }
    close(server_fd);
}

void free_multi_client_info(struct multi_client_info *info) {
    if (info) {
        if (info->client_fd >= 0) close(info->client_fd);
        if (info->django_fd >= 0) close(info->django_fd);
        free(info);
    }
}