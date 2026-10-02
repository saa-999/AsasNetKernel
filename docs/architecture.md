# Architecture Overview

This document describes the module layout and design of AsasNetKernel. Only implemented subsystems are covered in detail; modules still under development are listed separately.

---

## Module Map

```mermaid
flowchart TD
    subgraph Platform["Platform Abstraction"]
        asas_platform["asas/platform.h\nOS detection, fd types,\nsocket/epoll macros"]
        compiler["asas/compiler.h\nPack pragmas, LIKELY/UNLIKELY,\nalignment hints"]
    end

    subgraph Memory["Memory Subsystem"]
        sys_alloc["sys_alloc\nmmap / VirtualAlloc\npage-aligned allocation"]
        pool_template["pool_template.h\nASAS_DEFINE_POOL macro"]
        conn_pool["conn_pool\nconnPool / dataPool / ipPool"]
        net_buf["net_buf\nArena bump allocator"]
        sys_alloc --> pool_template
        pool_template --> conn_pool
        sys_alloc --> net_buf
    end

    subgraph Event["Event Layer"]
        asas_events["asas/event/events.h\nAsasEngine_t, asas_event_t"]
        asas_epoll["asas_epoll\nLinux epoll wrapper"]
        wepoll["wepoll\nWindows IOCP emulation"]
        asas_events --> asas_epoll
        asas_events -.->|not yet implemented| wepoll
    end

    subgraph Net["Networking"]
        socket["socket\nTCP bind"]
        asas_connection["asas_connection\nSession management"]
        ipv4["ipv4\nHeader build / parse"]
        checksum_mod["checksum\nRFC 1071"]
        ipv4 --> checksum_mod
    end

    subgraph App["Application Layer"]
        http["http\nHTTP/1.x request parser"]
        encryption["encryption\nOpenSSL TLS wrappers"]
        config["asas_config\nKey-value config loader"]
    end

    subgraph Support["Error Handling"]
        kerror["asas_kerror\nThread-local error state\n21 error codes"]
    end

    Platform --> Memory
    Platform --> Event
    Memory --> Net
    Event --> Net
    Net --> App
    kerror --> Memory
    kerror --> Event
    kerror --> Net

    style asas_connection stroke-dasharray: 5 5
    style wepoll stroke-dasharray: 5 5
```

Dashed borders indicate modules that are declared but not yet implemented.

---

## Subsystem Details

### Memory Subsystem

The memory subsystem is layered:

1. **`sys_alloc`** is the lowest layer — it requests anonymous memory pages from the OS (`mmap` on POSIX, `VirtualAlloc` on Windows) and releases them. All higher allocators build on this.

2. **`pool_template`** provides `ASAS_DEFINE_POOL`, a C macro that generates init/free functions for a typed slab pool. The macro calls `get_optimal_capacity()` to round the requested capacity up to a page-aligned boundary, then calls `asasPoolInit()`. The resulting pool is a flat array of fixed-size nodes linked into a freelist.

3. **`conn_pool`** instantiates three concrete pools using the macro: `connPool_t` (connection descriptors), `dataPool_t` (generic data nodes), and `ipPool_t` (IP packet buffers with MTU-sized payloads). Each pool type provides `rent_*` (allocate from freelist, inline) and `return_*` (return to freelist, with double-free guard) functions.

4. **`net_buf`** provides an arena (bump) allocator. An arena is a contiguous block from `asasPoolInit` where allocations simply advance an offset pointer (16-byte aligned). Requests larger than 4095 bytes are handled by a separate linked list of individually allocated large nodes. The `asas_arena_control()` function manages the arena's lifecycle via bitflags (free, reset, zero).

### Event Layer

The event layer wraps OS-specific I/O multiplexing behind a common interface:

- **`asas_epoll`** (Linux) — wraps `epoll_create1`, `epoll_ctl`, `epoll_wait` behind `asas_create`, `asas_control`, `asas_wait`, `asas_destroy`. The `AsasEngine_t` struct holds the epoll fd and a pre-allocated `epoll_event` buffer.

- **`wepoll`** (Windows) — the third-party `third_party/wepoll/wepoll.h`/`wepoll.c` library provides epoll-compatible functions over Windows IOCP. The AsasNet wrapper (`src/event/backend/asas_wepoll.c`) is **not yet implemented** (0 bytes).

- **`asas_events`** — intended as the unified abstraction layer over platform-specific backends. Currently **not yet implemented** (0 bytes). The header defines the shared types (`AsasEngine_t`, `asas_event_t`, `asas_data_t`) used by the epoll wrapper.

### Networking

- **`socket`** — creates a TCP socket, sets `SO_REUSEADDR`, and binds to `localhost:8080`. POSIX-only. Does not yet call `listen()`.

- **`ipv4`** — builds and parses raw 20-byte IPv4 headers. Includes fast inline functions for IP string ↔ uint32 conversion using a precomputed lookup table.

- **`checksum`** — implements the standard RFC 1071 internet checksum.

- **`asas_connection`** — declares session tracking types (`AsasSession_t`, `SessionState`) but is **not yet implemented** (0 bytes). The header is marked `[!] The file is not ready [!]`.

### Application Layer

- **`http`** — parses HTTP/1.x requests (method, path, version, selected headers, body) and can forward raw data to a backend socket (`send_raw_to_django`).

- **`encryption`** — initializes OpenSSL, creates TLS server contexts, loads PEM certificates, and binds client sockets to SSL sessions.

- **`config`** — loads simple key-value configuration files (`server_version`, `log_path`).

### Error Handling

`asas_kerror` provides thread-local error state (error code, message string, OS error code) accessible from any module. 21 error codes are defined, ranging from `ASAS_SUCCESS` (0) to `ASAS_ERR_OVERFLOW` (-20). Error-setting macros (`ASAS_SET_ERR_AND_RETURN`, `ASAS_SET_ERR_VOID`) are used throughout the codebase for consistent error propagation.

### Platform Abstraction

- **`asas/platform.h`** — compile-time OS detection (`__linux__`, `_WIN32`, `__APPLE__`, `__FreeBSD__`). Maps epoll constants and fd types to platform-appropriate values. Defines `ASAS_EPOLL_CLOSE`, `ASAS_SOCKET_CLOSE`, and `FD_RETURN` macros.

- **`asas/compiler.h`** — abstracts compiler differences: struct packing (`PACK_BEGIN`/`PACK_END`/`PACKED_ATTR`), branch prediction hints (`LIKELY`/`UNLIKELY`), alignment assumptions (`ASAS_ASSUME_ALIGNED`), prefetch hints, and loop unrolling pragmas.

---

## Not Yet Implemented

| Module | Header | Source Status |
|---|---|---|
| Connection management | `net/asas_connection.h` | `asas_connection.c` — 0 bytes |
| Unified event abstraction | `asas/event/events.h` | `src/event/events.c` — 0 bytes |
| Windows event wrapper | `third_party/wepoll/wepoll.h` | `src/event/backend/asas_wepoll.c` — 0 bytes |
| Server entry point | — | `examples/tcp-server/main.c` — stub (queries page size and exits) |

---

## Known Technical Debt

### Layering: `mm` depends on `event` and `net` through `conn_pool.h`

The layer order is `core` → `mm` → `event` → `net` → `net/protocols`, and a lower layer must not depend on a higher one. `src/mm/conn_pool.h` breaks this in two places:

- **mm → event:** `conn_node` stores an `asas_epoll_fd_t fd` and a `uint32_t events` mask, and the header includes `asas/platform.h` for that type. That header is the event backend's selector: it pulls in `<sys/epoll.h>` on Linux.
- **mm → net:** `ip_node` holds `uint8_t buff[MTU]`. `MTU` is a networking constant that currently sits in `asas/macro.h`. `ASAS_IP_NODE_PADDING` (516) sizes each node to 2048 bytes so that `buff` stays 16-byte aligned for `checksum()` in `src/net/checksum.c`.

This is intentionally left unchanged for now. The planned fix keeps the generic pool machinery (`src/mm/pool_template.h`) in `mm` and moves the `conn_node` / `ip_node` definitions to their users in `net`, using a neutral handle type instead of `asas_epoll_fd_t`.
