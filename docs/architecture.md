# Architecture Overview

**AsasNetKernel** is a specialized, agnostic network engine. It is designed to be completely unaware of application-layer protocols (L7), focusing solely on high-speed memory management, event multiplexing, and wire-level packet manipulation. It serves as a foundation for building Database Management Systems (DBMS) network layers, custom proxies, or advanced penetration testing tools.

---

## The Agnostic Architecture

```mermaid
flowchart TD
    subgraph Core["Core Foundation (Agnostic)"]
        mem["Memory Subsystem\n(Pools & Arenas)"]
        platform["Platform Macros & Errors"]
    end

    subgraph IO["I/O Multiplexing"]
        epoll["Linux epoll"]
        wepoll["Windows IOCP (wepoll)"]
    end

    subgraph Wire["Wire Layer (Packet Crafting)"]
        ipv4["IPv4 Headers"]
        chk["RFC 1071 Checksums"]
    end

    Core --> IO
    Core --> Wire
```

---

## Subsystem Details

### 1. Core Foundation (`src/core/`)
The foundational layer of the kernel. It has zero knowledge of networking concepts beyond buffer management.
- **System Allocator (`sys_alloc.c`):** Bypasses `malloc` to request direct anonymous pages from the OS (`mmap`/`VirtualAlloc`) for massive allocations.
- **Memory Pools (`conn_pool.c`):** Generates specialized slab pools for connection nodes, generic data nodes, and IP payload buffers. Uses strict double-free and exhaustion protections.
- **Arena Allocator (`net_buf.c`):** A contiguous bump allocator designed for handling transient data (like incoming socket streams). Falls back to linked lists for allocations larger than `4095` bytes.

### 2. I/O Multiplexing (`src/io/`)
Abstracts OS-level asynchronous I/O behind a standard interface.
- **Linux (`epoll/`):** Provides a high-performance wrapper around `epoll_create1`, `epoll_ctl`, and `epoll_wait`.
- **Windows (`wepoll/`):** Utilizes the `wepoll` library to translate `epoll` semantics over Windows I/O Completion Ports (IOCP), ensuring cross-platform high-concurrency without changing application logic.

### 3. Wire Layer (`src/wire/`)
Designed specifically for packet crafting, injection, and manipulation. This layer allows developers to write custom network tools by manually assembling L3/L4 headers.
- **IPv4 (`ipv4.c`):** Functions to build raw 20-byte IP headers, handle string-to-uint32 IP conversions using fast lookup tables, and verify header integrity.
- **Checksums (`checksum.c`):** Implementation of RFC 1071 (Internet Checksum), mandatory for raw IP, TCP, and UDP packet injection.

---

## Design Philosophy

- **Zero Application Bias:** No HTTP, no TLS, no JSON parsing. The kernel handles bytes and sockets.
- **Mechanical Sympathy:** Data structures are padded and aligned (e.g., 16-byte arena alignment) to prevent CPU cache misses.
- **Developer Extensibility:** By exposing raw `wire/` manipulation and agnostic `core/` memory pools, developers can plug in custom DBMS protocols or raw packet sniffers directly into the event loop.
