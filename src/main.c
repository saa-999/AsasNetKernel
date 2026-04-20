#include "net/asas_socket.h"
#include "net/asas_connection.h"
#include "net/asas_epoll.h"
#include "http.h"
#include "encryption.h"
#include "asas_config.h"
// --- IGNORE ---
// Debugging utility to print multi_client_info
int main(void){

    struct multi_client_info *client_info = malloc(sizeof(struct multi_client_info));
    memset(client_info, 0, sizeof(*client_info));
    client_info->django_server = malloc(sizeof(struct django_server_info));
    memset(client_info->django_server, 0, sizeof(*client_info->django_server));
    client_info->django_server->ip = "127.0.0.1";
    client_info->django_server->port = 8000;
    int main_fd = init_server_socket("8080", 10);
    client_info->client_fd = init_client_socket(main_fd);
    client_info->django_fd = handle_django_connection(client_info->django_server);

    while (1) {
        manage_multiple_clients(main_fd);
        
    }
}