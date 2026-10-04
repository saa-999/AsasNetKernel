# API Reference

This document describes the C interfaces that exist in the source tree. Headers under `include/asas/` are public and are included as `"asas/..."`. Headers under `src/` are private to the library and are listed here because other library code uses them.

---

## Memory Subsystem

More detail, including the include rules and open audit items, is in [mm/README.md](mm/README.md).

### System Allocator (`src/mm/sys_alloc.h`, private)

| Function | Signature | Description |
|---|---|---|
| `get_os_page_size` | `size_t get_os_page_size()` | OS page size, cached after the first call. `sysconf(_SC_PAGESIZE)` on POSIX (falls back to 4096 and sets `ASAS_ERR_OS_GET_SIZE_PAGE` if it fails), `GetSystemInfo` on Windows. |
| `asasPoolInit` | `void* asasPoolInit(size_t node_size, size_t capacity)` | Maps `node_size * capacity` bytes of zero-filled anonymous memory: `mmap(... MAP_PRIVATE|MAP_ANONYMOUS|MAP_POPULATE)` on POSIX, `VirtualAlloc(MEM_COMMIT|MEM_RESERVE)` on Windows. Returns `NULL` on failure. A zero argument sets `ASAS_ERR_INVALID_ARGS`; a multiplication overflow sets `ASAS_ERR_OVERFLOW`; an OS failure sets `ASAS_ERR_MMAP_FAILED` (POSIX) or `ASAS_ERR_OS_ALLOC_FAIL` (Windows). |
| `asasPoolFree` | `void asasPoolFree(void *ptr, size_t size)` | Releases a mapping (`munmap` / `VirtualFree`). Does nothing for a `NULL` pointer or zero size. Failure sets `ASAS_ERR_FREE_FAIL`. |

| Macro | Description |
|---|---|
| `ASAS_TOTAL_SIZE(node_size, capacity, out)` | `node_size * capacity` with overflow detection (`__builtin_mul_overflow` on GCC/Clang, a division check elsewhere). Evaluates to `0` on overflow. |

### Pool Template (`src/mm/pool_template.h`, private)

| Item | Description |
|---|---|
| `get_optimal_capacity(node_size, capacity)` | Returns the capacity rounded up so that `node_size * result` is a whole number of OS pages. Returns `0` if the request cannot be represented. |
| `ASAS_DEFINE_POOL(POOL_TYPE, NODE_TYPE, POOL_NAME_STR)` | Generates `init_<POOL_TYPE>(capacity)` and `free_<POOL_TYPE>(pool)`. The struct names passed in must match exactly because the macro builds the function names by concatenation. |

`init_*` behaviour: `capacity == 0` or an overflowing capacity returns `NULL` with `ASAS_ERR_INVALID_ARGS`; the control block is `malloc`'d (`ASAS_ERR_ALLOC_FAIL` on failure); the node array comes from `asasPoolInit`; `available_count = capacity = optimal capacity`; `warning_threshold = capacity >> 4`; all nodes are chained into a freelist.

`free_*` behaviour: does nothing for `NULL`; if `available_count != capacity` (a node is still rented) it sets `ASAS_ERR_INVALID_ARGS` ("CRITICAL LEAK") and frees nothing; otherwise it unmaps the array and frees the control block.

### Node Pools (`src/mm/conn_pool.h`, private)

All three pools share one control-block shape: `pool_array`, `free_head`, `available_count`, `capacity`, `status_flags` (bit 0 = `FLAG_WARNING_ISSUED`), `warning_threshold`.

| Pool | Node | Fields | Size (64-bit) | In-use marker |
|---|---|---|---|---|
| `connPool_t` | `conn_node_t` | `fd`, `status`, `events`, `data_link`, `next` | 32 B | `status != 0` |
| `dataPool_t` | `data_node_t` | `next`, `data` | 16 B | `data != NULL` |
| `ipPool_t` | `ip_node_t` | `next`, `payload_len`, `buff[MTU]`, `_reserved_padding[516]` | 2048 B | `payload_len != 0` |

Functions (replace `conn` with `data` or `ip` for the other pools; the pool type names are `connPool_t`, `dataPool_t`, `ipPool_t`):

| Function | Description |
|---|---|
| `connPool_t* init_connPool_t(size_t capacity)` | Creates a pool (see above). |
| `void free_connPool_t(connPool_t *pool)` | Destroys a pool once every node has been returned. |
| `conn_node_t* rent_conn_node(connPool_t *pool)` | `static inline`, O(1). Pops the freelist head. Returns `NULL` with `ASAS_ERR_POOL_EMPTY` if the pool is `NULL`, uninitialised or exhausted. Before popping, sets `ASAS_ERR_POOL_LOW` once when `available_count <= warning_threshold`. Does **not** write the in-use marker: the caller must. |
| `void return_conn_node(connPool_t *pool, conn_node_t *node)` | Pushes the node back on the freelist and resets it (`data_link`, `events`, `fd`, `status` for connections; `data` for data nodes; `payload_len` for IP nodes, whose `buff` is not cleared). Rejects, with an error and without changing the pool: a `NULL` argument (`ASAS_ERR_INVALID_ARGS`), a node whose in-use marker is already cleared (`ASAS_ERR_DOUBLE_FREE`), and a pool that is already full (`ASAS_ERR_DOUBLE_FREE`). Reports `ASAS_ERR_POOL_RECOVERED` once when the count is back above the threshold. |

Rented nodes are not zeroed, and a node's marker must be non-zero before it is returned. A pool must be used from one thread only (no atomics). `ASAS_CONN_DEFAULT` (4096) is defined in `conn_pool.h` but nothing uses it yet.

### Arena Allocator (`include/asas/mm/net_buf.h`, public)

| Function | Signature | Description |
|---|---|---|
| `asas_arena_create` | `asas_arena_t* asas_arena_create(size_t initial_capacity)` | Maps one block holding the `asas_arena_t` header (32 B) and `initial_capacity` bytes of payload. `ASAS_DEFAULT_ARENA_SIZE` is 16 KiB. Returns `NULL` with `ASAS_ERR_INVALID_ARGS` for a zero or oversized capacity. |
| `asas_arena_alloc` | `void* asas_arena_alloc(asas_arena_t *arena, size_t size)` | Bump-allocates `size` bytes, rounded up to 16. `size` must be 1 to `ASAS_MAX_ALLOC_FROM_ARENA` (4095), otherwise it returns `NULL` with `ASAS_ERR_EXCEEDS_MAX_ALLOC`. If the rounded size does not fit in the remaining room, the block comes from its own mapping linked into `large_list`. `arena` is not checked for `NULL`. |
| `asas_arena_control` | `void asas_arena_control(uint32_t flags, asas_arena_t *arena)` | Applies the flags below in this fixed order. A `NULL` arena is ignored. |

| Flag | Value | Effect |
|---|---|---|
| `ASAS_MEM_FREE` | `0x001` | Frees the large list, then the arena itself (terminal: the pointer is dangling afterwards). |
| `ASAS_MEM_FREE_LARGE` | `0x002` | Frees every large node. |
| `ASAS_MEM_RESET` | `0x004` | `offset = 0` (the bytes are not cleared). |
| `ASAS_MEM_RESET_LARGE` | `0x008` | Same as `ASAS_MEM_FREE_LARGE`. |
| `ASAS_MEM_ZERO` | `0x010` | `memset` the used part of the main block. |
| `ASAS_MEM_ZERO_LARGE` | `0x020` | `memset` every large node's payload. |

Order of execution: `ZERO`, `ZERO_LARGE`, `RESET`, `RESET_LARGE` / `FREE_LARGE` / `FREE` (large list), `FREE` (arena).

---

## Event Subsystem

### Engine API (`include/asas/event/epoll.h`)

| Function | Signature | Description |
|---|---|---|
| `asas_create` | `AsasEngine_t* asas_create(int max_events)` | Allocates the engine and a private `epoll_event` buffer in one block and calls `epoll_create1(EPOLL_CLOEXEC)`. `max_events` must be 1 to 65536 (`ASAS_ERR_INVALID_ARGS` otherwise). Failures set `ASAS_ERR_ALLOC_FAIL` or `ASAS_ERR_EPOLL_CREATE_FAIL`. |
| `asas_destroy` | `void asas_destroy(AsasEngine_t *engine)` | Closes the descriptor and frees the engine. See the known defect in [architecture.md](architecture.md#known-defects-found-by-reading-the-source). |
| `asas_control` | `int asas_control(AsasEngine_t *engine, int op, int fd, uint32_t flags, void *user_data)` | Wraps `epoll_ctl`. `op` is `ASAS_CTL_ADD`, `ASAS_CTL_MOD` or `ASAS_CTL_DEL`. For ADD/MOD, `flags` is the interest mask and `user_data` is stored in `event.data.ptr`. Returns `0`, or `-1` with `ASAS_ERR_EPOLL_CREATE_FAIL` (the code is reused for `epoll_ctl` failures). The definition takes `asas_epoll_fd_t fd`; the header says `int fd`. |
| `asas_wait` | `int asas_wait(AsasEngine_t *engine, int timeout_ms, asas_event_t *events, int max_events)` | Wraps `epoll_wait` for at most `min(max_events, engine->max_event)` events and copies `events` and `data.ptr` into the caller's array. Returns the number of events, `0` on timeout or `EINTR`, `-1` on error (`ASAS_ERR_EPOLL_WAIT_FAIL` or `ASAS_ERR_INVALID_ARGS`). |

### Types (`include/asas/event/events.h`)

| Type | Description |
|---|---|
| `AsasEngine_t` | `fd`, `max_event`, `internal_events` (private buffer). |
| `asas_event_t` | Result record: `uint32_t events` and `asas_data_t data`. |
| `asas_data_t` | Union of `void *ptr`, `int fd`, `uint32_t u32`, `uint64_t u64`. |

### Platform Constants (`include/asas/platform.h`)

`ASAS_POLLIN`, `ASAS_POLLOUT`, `ASAS_POLLERR`, `ASAS_POLLHUP`, `ASAS_POLLRDHUP`, `ASAS_POLLET`, `ASAS_POLLONESHOT` and `ASAS_CTL_ADD` / `ASAS_CTL_DEL` / `ASAS_CTL_MOD` map to the `EPOLL*` constants on Linux and, through wepoll, on Windows. `asas_epoll_fd_t` is `int` on POSIX and `void*` on Windows. The only backend is `src/event/backend/asas_epoll.c`; BSD/macOS have constants but no backend.

---

## Networking

### Socket (`include/asas/net/socket.h`)

Flag bits: `TCP` (0x01), `UDP` (0x02), `IPV4` (0x04), `IPV6` (0x08), `IPANY` (0x10).

| Type | Fields |
|---|---|
| `port_t` | `const char *port`, `uint32_t flags` (`TCP` or `UDP`), `port_t *next` |
| `ip_config_t` | `char *ip`, `uint8_t flags` (`IPV4`, `IPV6` or `IPANY`) |
| `config_t` | `port_t *port`, `ip_config_t *ip`, `uint8_t flags` |
| `socket_t` | `asas_epoll_fd_t fd`, `uint8_t flags` (`TCP` or `UDP`), `socket_t *next` |

| Function | Signature | Description |
|---|---|---|
| `init_socket` | `socket_t* init_socket(config_t *config)` | Opens one non-blocking socket per `port_t` and returns them as a linked list (`NULL` if none came up). `config` or `config->ip` being `NULL`, or no family flag set, returns `NULL` with `ASAS_ERR_INVALID_ARGS`. `IPANY` binds the wildcard address on any family (IPv6 sockets are dual-stack). TCP sockets are put in the listening state with a backlog of 100; UDP sockets are only bound. A port whose socket cannot be set up is skipped and the remaining ports are still returned (the thread-local error may be set by the failing step); an allocation failure returns `NULL` with `ASAS_ERR_ALLOC_FAIL`. |

`socket.c` uses POSIX headers directly (`sys/socket.h`, `netdb.h`, `fcntl.h`). The caller owns the returned list and the descriptors; there is no close function yet.

### IPv4 (`include/asas/net/protocols/ipv4.h`)

| Function | Signature | Description |
|---|---|---|
| `build_ipv4_header` | `void build_ipv4_header(asas_ipv4_hdr_t *header, IPv4_t *params, uint16_t payload_len)` | Fills a packed 20-byte header in network byte order: `version_ihl = 0x45`, `tot_len = 20 + payload_len`, `check = 0`. The caller computes the checksum afterwards. No IP options. |
| `asas_ipv4_rcv` | `int asas_ipv4_rcv(const uint8_t *buf, size_t buflen, IPv4_t *ip)` | Validates and parses a raw IPv4 packet into `IPv4_t` (host byte order). Returns `0`, or one of `ASAS_ERR_PACKET_TOO_SHORT`, `ASAS_ERR_IP_NOT_V4`, `ASAS_ERR_MALFORMED_HEADER`, `ASAS_ERR_BAD_CHECKSUM`, `ASAS_ERR_LENGTH_MISMATCH` (also stored in `asas_last_kerror`). `buf` must be 16-byte aligned because the header checksum calls `checksum()`. |
| `uint32_to_ip_str` | `void uint32_to_ip_str(uint32_t ip, char *buf)` | Inline. Formats a host-order address with the `asas_ip_lut` table. `buf` must hold at least `ASAS_IPV4_STR_LEN` (16) bytes. |
| `ip_to_uint32` | `uint32_t ip_to_uint32(const char *ip)` | Inline. Parses dotted decimal. Returns `0` on malformed input. The result is in host order; apply `htonl` before using it on the wire. |

### Checksum (`include/asas/net/checksum.h`)

| Function | Signature | Description |
|---|---|---|
| `checksum` | `unsigned short checksum(const void *buff, int len)` | RFC 1071 one's-complement checksum. Returns the complement of the folded sum, so a valid IPv4 header checksums to `0`. `buff` must be 16-byte aligned (checked by an `assert`, which the default `-DNDEBUG` build removes). |

---

## Error Handling (`include/asas/kerror.h`)

**Thread-local state:**

| Variable | Type | Description |
|---|---|---|
| `asas_last_kerror` | `int8_t` | Last code from `asas_kerror_t`. Not reset by successful calls. |
| `asas_last_kerror_msg` | `const char*` | Message for the last error (a string literal). |
| `asas_last_os_error` | `int32_t` | `errno` (POSIX) or `GetLastError()` (Windows) at the time of the error. |

**Macros:** `ASAS_SET_ERR_AND_RETURN(err, msg, ret)`, `ASAS_SET_ERR_VOID(err, msg)`, `ASAS_SET_ERR_NON_RETURN(err, msg)` (sets without returning; used for pool warnings). `asas_kstrerror()` returns the last message.

**Codes:**

| Code | Name | Raised by |
|---|---|---|
| 0 | `ASAS_SUCCESS` | initial value |
| -1 | `ASAS_ERR_INVALID_ARGS` | all layers |
| -2 | `ASAS_ERR_OS_ALLOC_FAIL` | `asasPoolInit` (Windows) |
| -3 | `ASAS_ERR_MMAP_FAILED` | `asasPoolInit` (POSIX) |
| -4 | `ASAS_ERR_POOL_EMPTY` | `rent_*_node` |
| -5 | `ASAS_ERR_OS_GET_SIZE_PAGE` | `get_os_page_size` |
| -6 | `ASAS_ERR_FREE_FAIL` | `asasPoolFree` |
| -7 | `ASAS_ERR_ALLOC_FAIL` | `malloc` failures |
| -8 | `ASAS_ERR_EPOLL_CREATE_FAIL` | `asas_create`; also `asas_control` |
| -9 | `ASAS_ERR_EPOL_FLAG_FAIL` | defined, never raised |
| -10 | `ASAS_ERR_EPOLL_WAIT_FAIL` | `asas_wait` |
| -11 | `ASAS_ERR_POOL_RECOVERED` | `return_*_node` (informational) |
| -12 | `ASAS_ERR_POOL_LOW` | `rent_*_node` (warning) |
| -13 | `ASAS_ERR_PACKET_TOO_SHORT` | `asas_ipv4_rcv` |
| -14 | `ASAS_ERR_IP_NOT_V4` | `asas_ipv4_rcv` |
| -15 | `ASAS_ERR_MALFORMED_HEADER` | `asas_ipv4_rcv` |
| -16 | `ASAS_ERR_BAD_CHECKSUM` | `asas_ipv4_rcv` |
| -17 | `ASAS_ERR_LENGTH_MISMATCH` | `asas_ipv4_rcv` |
| -18 | `ASAS_ERR_EXCEEDS_MAX_ALLOC` | `asas_arena_alloc` |
| -19 | `ASAS_ERR_DOUBLE_FREE` | `return_*_node` |
| -20 | `ASAS_ERR_OVERFLOW` | `asasPoolInit` |
| -21 | `ASAS_ERR_BLOCKING_FAIL` | `socket.c` (`fcntl`) |
| -22 | `ASAS_ERR_ADRRINFO_FAIL` | `socket_fd` (`getaddrinfo`) |
| -23 | `ASAS_ERR_BIND_FAIL` | defined, never raised |
| -24 | `ASAS_ERR_LISTEN_FAIL` | `socket_fd` (`listen`) |

---

## Not Yet Implemented

| Item | Status |
|---|---|
| `src/net/tcp-server/accept.c`, `accept.h` | 0 bytes. No accept loop and no connection management. |
| `src/event/events.c` | 0 bytes. |
| `src/event/backend/asas_wepoll.c` | 0 bytes. Windows runs through `asas_epoll.c` and wepoll. |
| `include/asas/net/endpipline.h` | Empty skeleton. |

The HTTP parser, the OpenSSL/TLS wrappers, the configuration loader and the `asas_connection` session module that earlier versions of this document described were removed from the tree in commit `5a817b0`.
