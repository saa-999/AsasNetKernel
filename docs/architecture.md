# Architecture Overview

This document describes the module layout and runtime behaviour of AsasNetKernel as it exists in the source tree. Files that are empty and pieces that exist but are not yet wired together are called out explicitly.

---

## Module Map

```mermaid
flowchart TD
    subgraph Example["Example (examples/tcp-server)"]
        main["main.c\narena, CLI parse, init_socket,\nthen while(1){}"]
    end

    subgraph Net["Networking (include/asas/net, src/net)"]
        socket["socket\ninit_socket / socket_fd\nTCP + UDP listeners"]
        accept["tcp-server/accept.c, accept.h\nEMPTY"]
        ipv4["protocols/ipv4\nheader build / parse, IP lookup table"]
        checksum_mod["checksum\nRFC 1071"]
        ipv4 --> checksum_mod
    end

    subgraph Event["Event layer (include/asas/event, src/event)"]
        events_h["events.h\nAsasEngine_t, asas_event_t"]
        asas_epoll["backend/asas_epoll.c\nasas_create / control / wait / destroy"]
        wepoll["third_party/wepoll\nepoll over IOCP (Windows only)"]
        events_c["events.c, backend/asas_wepoll.c\nEMPTY"]
        asas_epoll --> events_h
        asas_epoll -.->|Windows| wepoll
    end

    subgraph Memory["Memory (include/asas/mm, src/mm)"]
        net_buf["net_buf\narena allocator (public)"]
        conn_pool["conn_pool\nconnPool / dataPool / ipPool"]
        pool_template["pool_template.h\nASAS_DEFINE_POOL"]
        sys_alloc["sys_alloc\nmmap / VirtualAlloc"]
        conn_pool --> pool_template --> sys_alloc
        net_buf --> sys_alloc
    end

    subgraph Core["Core and platform headers"]
        kerror["kerror\nthread-local errors, 25 codes"]
        platform["platform.h, compiler.h, macro.h"]
    end

    main --> socket
    main --> net_buf
    Net --> Core
    Event --> Core
    Memory --> Core

    style accept stroke-dasharray: 5 5
    style events_c stroke-dasharray: 5 5
```

Dashed borders indicate files that exist but are empty (0 bytes).

The intended layer order is `core` → `mm` → `event` → `net` → `net/protocols`; a lower layer must not depend on a higher one. One known violation is listed under [Known Technical Debt](#known-technical-debt).

---

## What Runs Today

`build/Alpha` (from `examples/tcp-server/main.c`) does the following and nothing else:

1. `asas_arena_create(4094)` creates an arena and `config_t` / `ip_config_t` are allocated from it.
2. `press(argc, argv, config)` parses the command line into `config_t`.
3. `init_socket(config)` opens one non-blocking socket per requested port.
4. It prints `server is run` and spins in `while(1){}`.

Nothing registers the sockets with the event engine and nothing calls `accept()`, so no connection is ever served. The pools (`connPool_t`, `dataPool_t`, `ipPool_t`), the event engine and the IPv4 parser are complete library code, but the example does not call them yet.

Command-line flags understood by `press()`:

| Flag | Effect |
|---|---|
| `-tcp` / `-udp` | Protocol of the `--port` entries that follow (default TCP) |
| `--port N` | Appends a `port_t` (malloc'd) to the end of `config->port` |
| `-v4 IP` / `-v6 IP` | `ip->flags = IPV4` / `IPV6`, `ip->ip = IP` |
| `-any_ip` | `ip->flags = IPANY` (wildcard bind) |

Example: `Alpha -tcp --port 8080 --port 9090 -udp --port 5353 -v4 0.0.0.0`

---

## Subsystem Details

### Core

- **`asas/kerror.h`, `src/core/kerror.c`** — three thread-local variables: `asas_last_kerror` (`int8_t` code), `asas_last_kerror_msg` (pointer to a string literal) and `asas_last_os_error` (`errno` / `GetLastError()` at the time of the call). 25 codes, `0` to `-24` (see [api.md](api.md#error-handling)). The state is sticky: a successful call does not reset it, so always test the return value first. Pool warnings (`ASAS_ERR_POOL_LOW`, `ASAS_ERR_POOL_RECOVERED`) use the same channel through `ASAS_SET_ERR_NON_RETURN`, so a successful `rent_*_node` can leave `ASAS_ERR_POOL_LOW` behind.
- **`asas/platform.h`** — compile-time OS selection. Defines the `ASAS_POLL*` / `ASAS_CTL_*` constants, `asas_epoll_fd_t` (`int` on POSIX, `void*` on Windows), `FD_RETURN` and the close macros.
- **`asas/compiler.h`** — `LIKELY` / `UNLIKELY`, `ASAS_ASSUME_ALIGNED`, `ASAS_PREFETCH`, `ASAS_UNROLL`, and the struct packing macros (`PACK_BEGIN` / `PACK_END` / `PACKED_ATTR`).
- **`asas/macro.h`** — `MTU` (1516), `ASAS_IPV4_STR_LEN` (16), `ASAS_SIZE_MAX_SAFE`, `ASAS_RESTRICT`.

### Memory

Detailed documentation lives in [mm/README.md](mm/README.md). Summary:

1. **`sys_alloc`** is the lowest layer. `asasPoolInit(node_size, capacity)` checks the multiplication for overflow (`ASAS_TOTAL_SIZE`) and maps anonymous pages: `mmap(PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS|MAP_POPULATE)` on POSIX, `VirtualAlloc(MEM_COMMIT|MEM_RESERVE)` on Windows. The pages come back zero-filled and pre-faulted. `asasPoolFree` releases them.

2. **`pool_template.h`** provides `ASAS_DEFINE_POOL(POOL, NODE, NAME)`, which generates `init_POOL()` and `free_POOL()`. `get_optimal_capacity()` rounds the requested capacity up to whole OS pages. `init_*` allocates the pool control block with `malloc`, maps the node array with `asasPoolInit`, sets `warning_threshold = capacity >> 4`, and chains every node into a freelist in one pass. `free_*` refuses (and frees nothing) while any node is still rented.

3. **`conn_pool`** instantiates three pools:

   | Pool | Node | Size (64-bit) | In-use marker | Reset by `return_*` |
   |---|---|---|---|---|
   | `connPool_t` | `conn_node_t` {fd, status, events, data_link, next} | 32 B | `status != 0` | `data_link`, `events`, `fd`, `status` |
   | `dataPool_t` | `data_node_t` {next, data} | 16 B | `data != NULL` | `data` |
   | `ipPool_t` | `ip_node_t` {next, payload_len, buff[MTU], padding} | 2048 B | `payload_len != 0` | `payload_len` (`buff` is not cleared) |

   `rent_*_node` pops the freelist head (O(1), inline); `return_*_node` pushes it back (LIFO). `rent` does not write the in-use marker, so the caller must set it, or `return_*_node` reports `ASAS_ERR_DOUBLE_FREE`. `return` rejects a NULL argument, a cleared marker and a full pool. There are no atomics: each pool belongs to one thread.

   The low-water warning is a two-state hysteresis. `rent` sets `ASAS_ERR_POOL_LOW` once when `available_count <= warning_threshold` and raises `FLAG_WARNING_ISSUED`; `return` reports `ASAS_ERR_POOL_RECOVERED` once when the count is back above the threshold and clears the flag.

   `ip_node_t` is sized to 2048 bytes so that `buff` (offset 16 in a page-aligned mapping) is always 16-byte aligned, as `checksum()` requires.

4. **`net_buf`** is the arena (bump) allocator, the only public part of `mm`. One mapping holds the `asas_arena_t` header and the payload area; allocations advance `offset` (16-byte aligned, 1 to 4095 bytes). A request that does not fit in the remaining room is served from its own mapping (`asas_large_node_t`) linked into `large_list`; the arena never grows. `asas_arena_control()` applies `ASAS_MEM_*` flags in a fixed order: zero, zero large, reset, free large, free (terminal).

### Event Layer

The event layer wraps OS I/O multiplexing behind four functions in `asas/event/epoll.h`:

- **`asas_create(max_events)`** allocates `AsasEngine_t` and a private `epoll_event` buffer in one `malloc` block (`max_events` must be 1 to 65536) and calls `epoll_create1(EPOLL_CLOEXEC)`.
- **`asas_control(engine, op, fd, flags, user_data)`** wraps `epoll_ctl`. `flags` is the interest mask and `user_data` is stored in `event.data.ptr`, which is where a connection object would be attached.
- **`asas_wait(engine, timeout_ms, events, max_events)`** wraps `epoll_wait`, treats `EINTR` as "0 events", and copies `events` and `data.ptr` into the caller's `asas_event_t` array so callers never see the OS struct.
- **`asas_destroy(engine)`** closes the descriptor and frees the block (see [Known Defects](#known-defects-found-by-reading-the-source)).

`src/event/backend/asas_epoll.c` is the only backend and is built for every platform. On Linux it uses `<sys/epoll.h>`; on Windows it includes the vendored `third_party/wepoll/wepoll.h`, which implements the epoll API over IOCP (the Makefile adds `-Ithird_party/wepoll` only for objects under `src/event/backend/`). `platform.h` also defines kqueue-style constants for BSD/macOS, but no kqueue backend exists. `src/event/events.c` and `src/event/backend/asas_wepoll.c` are empty placeholders.

### Networking

- **`socket`** (`src/net/socket.c`, POSIX headers) — `init_socket(config_t*)` picks the address family from `ip->flags` (`IPANY` → `AF_UNSPEC` wildcard, `IPV4` → `AF_INET`, `IPV6` → `AF_INET6`) and walks the `port_t` list. For each port, `socket_fd()` runs `getaddrinfo`, then `socket` → `SO_REUSEADDR` → (IPv6) `IPV6_V6ONLY = 0` → `bind` on the first candidate that works, switches the socket to non-blocking with `fcntl`, returns UDP sockets as they are, and calls `listen(fd, 100)` for TCP. Each success becomes a `socket_t` {fd, flags, next} appended to the returned list. A port whose socket fails is skipped silently.
- **`ipv4`** (`src/net/protocols/ipv4.c`) — `asas_ipv4_hdr_t` is a packed 20-byte header. `build_ipv4_header()` fills it in network byte order with `version_ihl = 0x45` and `check = 0` (the caller computes the checksum). `asas_ipv4_rcv()` validates in this order: length ≥ 20, version 4, header-length checks, header checksum, `tot_len <= buflen`, and fills an `IPv4_t` in host order. `asas_ip_lut[256]` backs `uint32_to_ip_str()`; `ip_to_uint32()` is a hand parser that returns 0 on malformed input.
- **`checksum`** (`src/net/checksum.c`) — RFC 1071 one's-complement sum, 16 bytes per iteration into a 64-bit accumulator. It requires a 16-byte-aligned buffer.
- **`net/endpipline.h`** is an empty skeleton.

`ip_node_t` plus `asas_ipv4_rcv()` plus `checksum()` form a raw-packet path; `conn_node_t` plus `data_node_t` form a stream path. Nothing yet connects a socket's bytes to either of them.

---

## Connection Management: Design and Status

The types are in place for the following event-loop design. The status column is what exists in source today.

| Step | API | Status |
|---|---|---|
| Build the pools | `init_connPool_t`, `init_dataPool_t`, `init_ipPool_t` | exists, not called by the example |
| Create the engine | `asas_create` | exists, not called |
| Open listeners | `init_socket` | exists, called by `main.c` |
| Register listeners | `asas_control(ADD, listen_fd, ASAS_POLLIN, ctx)` | API exists, not called |
| Wait | `asas_wait` | API exists, not called |
| Dispatch | `event.data.ptr` → listener or `conn_node_t`, `event.events` | not written |
| Accept | `accept()` loop in `src/net/tcp-server/accept.c` | file is empty |
| Claim a slot | `rent_conn_node`; `NULL` means exhausted, refuse the connection | pool exists, caller not written |
| Register the client | `asas_control(ADD, client_fd, mask, conn_node*)` | not written |
| Stage data | `rent_data_node` chained on `conn_node->data_link`; raw packets in `rent_ip_node` | pools exist, callers not written |
| Close one connection | `asas_control(DEL)`, `close`, `return_data_node`…, `return_conn_node` | `return_*` exist, caller not written |
| Shut down | return every node, `free_*Pool`, `asas_destroy` | exist |

A connection node moves through: free (in the freelist, `status == 0`) → rented (off the freelist, `status` still 0) → active (`status != 0`, registered in epoll) → closing → free again. Only `status == 0` versus `status != 0` is defined in code; the state names are descriptive.

---

## Not Yet Implemented

| Item | Status |
|---|---|
| Accept loop / connection management | `src/net/tcp-server/accept.c` and `accept.h` are 0 bytes |
| Event loop in the example | `main.c` spins in `while(1){}` |
| Unified event abstraction | `src/event/events.c` is 0 bytes |
| Separate Windows event wrapper | `src/event/backend/asas_wepoll.c` is 0 bytes; Windows runs through `asas_epoll.c` + wepoll |
| kqueue backend (BSD/macOS) | none |
| `net/endpipline.h` | empty skeleton |

### Removed Modules

The HTTP request parser, the OpenSSL/TLS wrappers, the key-value config loader and the `asas_connection` session module were deleted in commit `5a817b0`. Older documentation described them as implemented; they are not in the tree, and the tests and fixtures that depended on them have been removed from `tests/`.

---

## Known Technical Debt

### Layering: `mm` depends on `event` and `net` through `conn_pool.h`

The layer order is `core` → `mm` → `event` → `net` → `net/protocols`, and a lower layer must not depend on a higher one. `src/mm/conn_pool.h` breaks this in two places:

- **mm → event:** `conn_node` stores an `asas_epoll_fd_t fd` and a `uint32_t events` mask, and the header includes `asas/platform.h` for that type. That header is the event backend's selector: it pulls in `<sys/epoll.h>` on Linux.
- **mm → net:** `ip_node` holds `uint8_t buff[MTU]`. `MTU` is a networking constant that currently sits in `asas/macro.h`. `ASAS_IP_NODE_PADDING` (516) sizes each node to 2048 bytes so that `buff` stays 16-byte aligned for `checksum()` in `src/net/checksum.c`.

This is intentionally left unchanged for now. The planned fix keeps the generic pool machinery (`src/mm/pool_template.h`) in `mm` and moves the `conn_node` / `ip_node` definitions to their users in `net`, using a neutral handle type instead of `asas_epoll_fd_t`.

### Known Defects (found by reading the source)

None of these is fixed yet. The two marked "reproduced" fail `tests/unit/test_socket_basic` on the current tree (Linux, glibc 2.39); the others were found by reading the code and have not been reproduced.

| Location | Defect |
|---|---|
| `src/net/socket.c:55` | **Reproduced.** `socket_fd` reads `p->ai_socktype` after `freeaddrinfo(res)` (line 49): use after free. AddressSanitizer reports a heap-use-after-free here. In practice the freed `addrinfo` is overwritten by the allocator, so UDP sockets are treated as TCP, `listen()` fails with `EOPNOTSUPP`, and every UDP port is dropped. |
| `src/net/socket.c:24` | **Reproduced.** The `addrinfo hints` struct is not zero-initialised; only three fields are set. The first `getaddrinfo` call can fail with valid input (`ASAS_ERR_ADRRINFO_FAIL`) while the same call succeeds the second time. |
| `src/net/socket.c:48` | The `return -50` path (nothing bound) leaves `res` unfreed. |
| `src/event/backend/asas_epoll.c:47` | `asas_destroy` closes the descriptor only when `FD_RETURN(fd)` is true, and `FD_RETURN` means "fd is invalid". A valid epoll descriptor is never closed. |
| `include/asas/event/epoll.h:14` | `asas_control` is declared with `int fd`, but defined (`asas_epoll.c:53`) with `asas_epoll_fd_t fd`. On Windows, where that type is `void*`, the declaration and definition disagree. |
| `src/net/protocols/ipv4.c:121` | The malformed-header test includes `ip_hdr->tos < header_len`, which compares the TOS byte with the header length and rejects normal packets with TOS 0. |
