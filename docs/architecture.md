# System Architecture

## Overview
Asas Server is a high-performance event-driven server designed for Linux. It utilizes a custom memory management system and an epoll-based event loop to handle concurrent connections efficiently.

## High-Level Diagram
```text
+----------------+      +------------------+      +-------------------+
|   Client(s)    | <--> |   Network Layer  | <--> |   Event Engine    |
+----------------+      | (socket/conn)    |      | (epoll)           |
                        +------------------+      +-------------------+
                                 ^                          |
                                 |                          v
                        +------------------+      +-------------------+
                        |   Memory Pool    | <--- |   Request Handler |
                        | (custom alloc)   |      | (http/config)     |
                        +------------------+      +-------------------+
```

## Modules

### Core Modules
- **Memory Management (`mem.c`)**: Custom pool-based allocator to minimize fragmentation and allocation overhead.
- **Event Engine (`asas_epoll.c`)**: Wrapper around Linux epoll for non-blocking I/O event dispatching.
- **Configuration (`asas_config.c`)**: Server settings parser and validator.

### Network Layer
- **Connection Handling (`asas_connection.c`)**: Manages individual client session state.
- **Socket Management (`asas_socket.h`)**: Low-level socket operations.

### Protocol Layer
- **HTTP Engine (`http.c`)**: Minimal HTTP protocol implementation for server-client communication.
- **Encryption (`encryption.c`)**: Secure data transmission layer.

## Data Flow
1. **Connection**: Client connects via TCP socket.
2. **Registration**: Connection is added to the epoll event loop.
3. **Event Wait**: Server enters `asas_wait` loop.
4. **Processing**: Upon `EPOLLIN`, data is read and passed to the HTTP parser.
5. **Response**: Response is generated using memory from the pool and sent back.
6. **Cleanup**: Connection is closed or kept alive; memory is reset or returned to pool.
