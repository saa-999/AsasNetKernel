# AsasNetKernel API Reference

AsasNetKernel is a zero-cost, agnostic network engine designed for raw performance and maximum control. It strips away application-layer bias (no HTTP, no TLS) and provides only the foundational building blocks for memory, I/O multiplexing, and wire-level packet manipulation.

## Core Foundation

### Memory Pools (`asas/core/conn_pool.h` & `asas/core/pool_template.h`)
Provides slab-based memory pools for connection tracking, generic data nodes, and MTU-sized IP payloads.
- `init_connPool_t(size_t capacity)`
- `rent_conn_node(connPool_t *pool)`
- `return_conn_node(connPool_t *pool, conn_node_t *node)`
- *(Equivalent functions exist for `dataPool_t` and `ipPool_t`)*

### Arena Allocator (`asas/core/net_buf.h`)
A fast bump allocator for transient request buffers, with fallback handling for oversized allocations.
- `asas_arena_create(size_t initial_capacity)`
- `asas_arena_alloc(asas_arena_t *arena, size_t size)`
- `asas_arena_control(uint32_t flags, asas_arena_t *arena)`

### System Allocator (`asas/core/sys_alloc.h`)
OS-level page allocation (`mmap` on POSIX, `VirtualAlloc` on Windows).
- `asasPoolInit(size_t count, size_t size)`
- `asasPoolFree(void* ptr, size_t size)`
- `get_os_page_size()`

### Error Handling (`asas/core/asas_kerror.h`)
Thread-local error tracking.
- `ASAS_SET_ERR_AND_RETURN(err, msg, ret)`
- `asas_kstrerror()`

---

## I/O Multiplexing

### Linux Epoll (`asas/io/asas_epoll.h`)
High-performance event notification wrapper for Linux.
- `asas_create(uint32_t max_events)`
- `asas_control(AsasEngine_t* engine, int op, asas_epoll_fd_t fd, asas_event_t* event)`
- `asas_wait(AsasEngine_t* engine, int timeout)`

### Windows IOCP (`asas/io/wepoll.h`)
Third-party `wepoll` implementation enabling epoll-like semantics over Windows I/O Completion Ports.

---

## Wire-Level Packet Crafting

### IPv4 Engine (`asas/wire/ipv4.h`)
Utilities for building, parsing, and verifying raw IPv4 headers.
- `ipv4_build_header(ipv4_header_t* header, ...)`
- `ipv4_verify_checksum(const ipv4_header_t* header)`

### Checksum (`asas/wire/checksum.h`)
Standard RFC 1071 internet checksum calculations.
- `calculate_internet_checksum(const void* vdata, size_t length)`

