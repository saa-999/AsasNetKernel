#ifndef _http_h
#define _http_h

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdio.h>
#define BUFFER 4094
/* 
   Hexadecimal values  
   for sql injection prevention
   block characters: ' " ; - # \ * % _ ( )
   items are in ASCII format
*/
#define HEXADECIMAL { \ 
    0x27, 0x22, 0x3B, 0x2D, 0x23, \
    0x5C, 0x2A, 0x25, 0x5F, 0x28, 0x29 \
}

typedef struct {
    char method[8];
    char path[256];
    char http_version[12];
    char host[100];
    char content_type[64];
    int content_length;
    char *body;
    int is_valid;
} HttpRequest;
// Function to parse raw HTTP request string into HttpRequest struct
HttpRequest* parse_http_request(const char *raw_request){
    HttpRequest *request = malloc(sizeof(HttpRequest));

    if (!request) {
        return NULL;
    }
    request->is_valid = 0; // Default to invalid
    request->body = NULL; // Initialize body to NULL
    request->content_length = 0; // Initialize content_length to 0

    // Parse request line
    sscanf(raw_request , "%7s %255s %11s", request->method, request->path, request->http_version);
    // Parse headers
    char *host_ptr = strstr(raw_request, "Host: ");
    if (host_ptr) {
        sscanf(host_ptr, "Host: %99s", request->host);
    }
    else{
        strcpy(request->host, ""); // Set to empty string if Host header is missing
    }
    char *content_type_ptr = strstr(raw_request, "Content-Type: ");
    if (content_type_ptr) {
        sscanf(content_type_ptr, "Content-Type: %63s", request->content_type); 
    }
    else{
        strcpy(request->content_type, ""); // Set to empty string if Content-Type header is missing
    }
    char *content_length_ptr = strstr(raw_request, "Content-Length: ");
    if(content_length_ptr){
        sscanf(content_length_ptr, "Content-Length: %d", &request->content_length);
    }
    else{
        request->content_length = 0; // Set to 0 if Content-Length header is missing
    }
    // Parse body
    char *body_ptr = strstr(raw_request, "\r\n\r\n");
    if(body_ptr){
        request->body = strdup(body_ptr + 4); // Move past the "\r\n\r\n"

        // Ensure body is not NULL if content_length > 0
        if(!request->body){
            free(request);
            return NULL;
        }
    }
    request->is_valid = 1; // Mark as valid after successful parsing
    return request;
}

#endif /* _http_h */