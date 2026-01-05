#ifndef _ENCRYPTION_H
#define _ENCRYPTION_H

/**
 * @file encryption.h
 * @brief SSL/TLS Encryption Module using OpenSSL.
 * * Handles context creation, certificate loading, and SSL structure initialization
 * to secure client connections.
 */

#include <openssl/ssl.h>
#include <openssl/err.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

/* --- Function Prototypes --- */

/**
 * @brief Initializes the SSL library (Legacy support).
 * Modern OpenSSL versions init automatically, but this ensures compatibility.
 */
void init_openssl();

/**
 * @brief Creates a new generic SSL Context (SSL_CTX).
 * Uses TLS_server_method() to support the latest safe protocols.
 * @return SSL_CTX* Pointer to the context, or NULL on failure.
 */
SSL_CTX *create_context();

/**
 * @brief Configures the SSL Context with Certificate and Private Key.
 * @param ctx The SSL Context to configure.
 * @param cert_file Path to the public certificate file (.crt or .pem).
 * @param key_file Path to the private key file (.key or .pem).
 */
void configure_ssl_context(SSL_CTX *ctx, const char *cert_file, const char *key_file);

/**
 * @brief Creates a new SSL structure for a specific connected client.
 * @param ctx The master SSL Context.
 * @param fd The client's file descriptor (socket).
 * @return SSL* Pointer to the SSL structure.
 */
SSL *create_ssl_client(SSL_CTX *ctx, int fd);

/**
 * @brief Cleans up and frees the SSL Context.
 */
void cleanup_openssl(SSL_CTX *ctx);

#endif /* _ENCRYPTION_H */