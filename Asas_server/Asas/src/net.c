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
    set_socket_nonblocking(new_socket_fd);

    // Optional: Log the IP here using print_storage(&client_addr)
    return new_socket_fd;
}

int handle_backend_connection(struct BackendServerInfo *backend_info) {
    int django_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (django_sock < 0) {
        perror("Socket creation failed");
        return -1;
    }

    struct sockaddr_in backend_addr;
    memset(&backend_addr, 0, sizeof(backend_addr));
    backend_addr.sin_family = AF_INET;
    backend_addr.sin_port = htons(backend_info->port);
    backend_addr.sin_addr.s_addr = inet_addr(backend_info->ip);

    if (connect(django_sock, (struct sockaddr *)&backend_addr, sizeof(backend_addr)) < 0) {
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

void print_django_info(struct BackendServerInfo  *info) {
    printf("Django Backend -> IP: %s , Port: %d\n", info->ip, info->port);
}

void print_multi_client_info(struct multi_client_info *info) {
    printf("Session -> Client FD: %d <==> Django FD: %d\n", info->client_fd, info->django_fd);
}

void *logs_client_file(void *arg) {
    // Take ownership of the allocated memory
    struct multi_client_info *info = (struct multi_client_info *)arg;
    
    // FIXED: logic loop was weird (while(1) then exit). Removed loop for one-time log.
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
/*
================================================================================================================================
change: file to event/moudle/asas_select.c
reason: The original implementation of manage_multiple_clients used unsafe function pointers and a while(1) loop that could lead to resource leaks and unresponsive behavior. The new implementation uses a proper event loop
===================================================================================================================================================================

void manage_multiple_clients(SSL *ssl, int django_fd) {
    // FIXED: Replaced unsafe function pointers with a real event loop using select
    fd_set master_set, read_set;
    char buffer[RECV_BUFFER_SIZE];
    int max_fd;
    int client_fd = SSL_get_fd(ssl);

    FD_ZERO(&master_set);
    FD_SET(client_fd, &master_set);
    FD_SET(django_fd, &master_set);

    max_fd = (client_fd > django_fd) ? client_fd : django_fd;

    while (1) {
        read_set = master_set;
        // Wait for activity
        if (select(max_fd + 1, &read_set, NULL, NULL, NULL) == -1) {
            perror("select error");
            break;
        }

        // 1. Data from Client (SSL) -> Send to Django
        if (FD_ISSET(client_fd, &read_set)) {
            int bytes_read = SSL_read(ssl, buffer, sizeof(buffer) - 1);
            if (bytes_read <= 0) {
                // Connection closed or error
                break; 
            }
            buffer[bytes_read] = '\0'; // Null-terminate for safe logging/parsing

            // Optional: Parse request to log it (using the fixed parser)
            HttpRequest *req = parse_http_request(buffer, bytes_read);
            if (req) {
               // printf("Proxying Request: %s %s\n", req->method, req->path);
                free_http_request(req);
            }

            // Forward RAW data to Django
            send_raw_to_django(django_fd, buffer, bytes_read);
        }

        // 2. Data from Django -> Send to Client (SSL)
        if (FD_ISSET(django_fd, &read_set)) {
            int bytes_read = read(django_fd, buffer, sizeof(buffer));
            if (bytes_read <= 0) {
                // Django closed connection
                break;
            }
            
            // Forward RAW data to Client via SSL
            if (SSL_write(ssl, buffer, bytes_read) <= 0) {
                break; // SSL Write error
            }
        }
    }
}
*/
void free_multi_client_info(struct multi_client_info *info) {
    if (info) {
        if (info->client_fd >= 0) close(info->client_fd);
        if (info->django_fd >= 0) close(info->django_fd);
        free(info);
    }
}