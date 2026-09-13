#include "asas/pipeline/http.h"

/* --- Implementation --- */

void extract_header(const char *raw, const char *header_name, char *dest, size_t dest_size) {
    char *header_end = strstr(raw, HEADER_END); // Find end of headers
    if (!header_end) {
        dest[0] = '\0';
        return;
    }
    
    // Iterate through headers line by line
    const char *current = raw;
    size_t header_name_len = strlen(header_name);

    /*
     fixed to correctly identify the start of each line and match headers
     to avoid false positives within body or don't read body headers 
    */
    while (current < header_end) {
        // Check if at start of line (or specifically after a newline)
        int is_start_of_line = (current == raw) || (*(current - 1) == '\n'); 
  
        if (is_start_of_line && strncmp(current, header_name, header_name_len) == 0) { // Match header name
            if (current[header_name_len] == ':') {
                current += header_name_len + 1;
                while (*current == ' ') current++;
                
                // Copy header value
                size_t i = 0;
                while (*current != '\r' && *current != '\n' && i < dest_size - 1) {
                    dest[i++] = *current++;
                }
                dest[i] = '\0';
                return;
            }
            // ASMPALY code 
        }
        current++; // Move to next character
    }
    dest[0] = '\0';
}

HttpRequest* parse_http_request(const char *raw_request, size_t raw_len) {
    HttpRequest *request = malloc(sizeof(HttpRequest));
    if (!request) return NULL;

    // Initialize HttpRequest fields
    memset(request, 0, sizeof(HttpRequest)); // Initialize all fields to zero
    request->is_valid = 0;
    request->body = NULL;
    request->body_len = 0;
    request->content_length = 0;

    // 1. Parse Request Line
    if (sscanf(raw_request, "%7s %255s %11s", request->method, request->path, request->http_version) != 3) {
        free(request);
        return NULL; // Malformed request line
    }

    // 2. Parse Headers using custom helper (handles spaces inside values)
    extract_header(raw_request, "Host", request->host, sizeof(request->host));
    extract_header(raw_request, "Content-Type", request->content_type, sizeof(request->content_type));

    // 3. Get Content-Length
    char len_str[20];
    extract_header(raw_request, "Content-Length", len_str, sizeof(len_str));
    if (strlen(len_str) > 0) {
        request->content_length = atoi(len_str);
    }

    // 4. Parse Body (Binary Safe)
    char *body_start = strstr(raw_request, "\r\n\r\n");
    if (body_start && request->content_length > 0) {
        if (request->content_length > BUFFER_SIZE) {
            // Safety limit
            free(request);
            return NULL;
        }
        
        body_start += 4; // Skip CRLFCRLF
        
        // Calculate how much data is actually available in raw_request
        // casting to (char*) to do pointer arithmetic safely
        long header_size = body_start - raw_request;
        long available_body = raw_len - header_size;
   
        // Ensure we don't read beyond available data
        if (available_body >= request->content_length) {
            request->body = malloc(request->content_length + 1); // +1 for null safety if string
            if (request->body) {
                memcpy(request->body, body_start, request->content_length);
                request->body[request->content_length] = '\0'; // Null terminate just in case it is text
                request->body_len = request->content_length;
            } else {
                // FIXED: Memory leak if malloc fails
                free(request);
                return NULL;
            }
        }
    }

    request->is_valid = 1;
    return request;
}

int send_raw_to_django(int django_fd, const char *data, int len) {
    // FIXED: Sending the struct pointer (sizeof(http)) was wrong. 
    // We now send the raw buffer data.
    int sent = write(django_fd, data, len);
    if (sent < 0) {
        perror("send to django failed");
    }
    return sent;
}

void free_http_request(HttpRequest *request) {
    if (request) {
        if (request->body) {
            free(request->body);
        }
        free(request);
    }
}