#ifndef _HTTP_H
#define _HTTP_H

/**
 * @file http.h
 * @brief HTTP Request Parser Module.
 *
 * A simple, lightweight HTTP request parser for C17.
 * Supports parsing method, path, version, headers, and binary-safe body extraction.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>

/* --- Constants --- */
#define HEADER_END "\r\n\r\n"
#define BUFFER_SIZE 8192  // Increased for better throughput

/* --- Data Structures --- */

/**
 * @brief Represents a parsed HTTP request.
 */
typedef struct {
    char method[8];          /**< HTTP Method (GET, POST, etc.) */
    char path[256];          /**< Request Path (e.g., /index.html) */
    char http_version[12];   /**< HTTP Version (e.g., HTTP/1.1) */
    char host[100];          /**< Host header value */
    char content_type[64];   /**< Content-Type header value */
    int content_length;      /**< Content-Length value */
    char *body;              /**< Pointer to dynamic body data */
    int body_len;            /**< Actual size of body (binary safe) */
    int is_valid;            /**< Flag: 1 if parsing succeeded, 0 otherwise */
} HttpRequest;

/* --- Function Prototypes --- */

/**
 * @brief Extracts a specific header value from the raw HTTP request.
 * * Handles line-start detection to avoid false positives in the body.
 * * @param raw The raw HTTP request string.
 * @param header_name The name of the header to find (e.g., "Host").
 * @param dest Buffer to store the extracted value.
 * @param dest_size Size of the destination buffer.
 */
// Removed 'static' from prototype so it can be used if needed, or kept internal in .c
// Ideally helper functions should not be in .h, but keeping as per user structure.
void extract_header(const char *raw, const char *header_name, char *dest, size_t dest_size);

/**
 * @brief Main function to parse a raw HTTP request.
 * * Allocates memory for the HttpRequest struct and its body.
 * * @param raw_request The raw request data received from the socket.
 * @param raw_len The total length of the raw data.
 * @return HttpRequest* Pointer to the parsed struct, or NULL on failure.
 */
HttpRequest* parse_http_request(const char *raw_request, size_t raw_len);

/**
 * @brief Frees the memory allocated for an HttpRequest.
 * * Cleans up both the body buffer and the struct itself.
 * * @param request Pointer to the HttpRequest to free.
 */
void free_http_request(HttpRequest *request);

/**
 * @brief Forwards raw data to the Django backend.
 * * Replaces the old django_recv which sent invalid pointers.
 * * @param django_fd The file descriptor for the backend.
 * @param data The raw data buffer.
 * @param len The length of data to send.
 * @return int Number of bytes sent, or -1 on error.
 */
int send_raw_to_django(int django_fd, const char *data, int len);

#endif /* _HTTP_H */