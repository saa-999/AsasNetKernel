# AsasNetKernel Architecture Overview

This document provides a comprehensive look at how **AsasNetKernel** operates internally, how its subsystems are interconnected, and the execution flow of the engine.

AsasNetKernel is an **Agnostic Network Engine**. It provides the raw, high-performance infrastructure (Memory, I/O, Wire-level parsing) required to build networking applications—such as custom DBMS protocols or raw packet manipulation tools—without enforcing any application-layer (L7) rules.

---

## Interconnection Graph

The following graph illustrates how the modules rely on each other. The core foundation handles memory and platform specifics, feeding into the I/O multiplexers and wire-level parsers.

```mermaid
flowchart TD
    subgraph Platform["Platform & Foundation (core/)"]
        asas_platform["asas_platform.h\nOS detection & Socket Macros"]
        compiler["compiler.h\nAlignment & LIKELY/UNLIKELY hints"]
        kerror["asas_kerror.c\nThread-local error states"]
    end

    subgraph Memory["Memory Subsystem (core/memory/)"]
        sys_alloc["sys_alloc.c\nOS Paging (mmap/VirtualAlloc)"]
        pool_template["pool_template.h\nMacro Slab Pool Generator"]
        conn_pool["conn_pool.c\nconnPool, dataPool, ipPool"]
        net_buf["net_buf.c\nArena Bump Allocator"]
        
        sys_alloc --> pool_template
        sys_alloc --> net_buf
        pool_template --> conn_pool
    end

    subgraph IO["I/O Multiplexing (io/)"]
        epoll["asas_epoll.c\nLinux Event Wrapper"]
        wepoll["wepoll.c\nWindows IOCP Emulation"]
    end

    subgraph Wire["Packet Crafting & Parsing (wire/)"]
        ipv4["ipv4.c\nIP Header Construction & Validation"]
        checksum["checksum.c\nRFC 1071 Checksum Math"]
        
        ipv4 --> checksum
    end

    Platform --> Memory
    Platform --> IO
    Memory --> IO
    Memory --> Wire
    Wire -.->|Injects/Parses Data from| IO
```

---

## How It Works Together (The Execution Flow)

While AsasNetKernel does not dictate what you build, all applications built on it follow a highly optimized, predictable lifecycle:

### 1. Initialization (The Core)
Before any network activity occurs, the kernel relies on the **Platform & Foundation** layer to ensure cross-platform compatibility. 
- The engine uses `sys_alloc.c` to request massive, page-aligned chunks of memory directly from the OS (bypassing the slow standard `malloc`).
- `pool_template.h` generates highly specific memory pools (`connPool`, `dataPool`) using this memory. These pools sit ready to assign memory to incoming connections in `O(1)` time.
- `asas_kerror.c` sets up the thread-local error tracking, ensuring any failure in allocation or sockets is immediately traceable.

### 2. The Event Loop (I/O)
Once memory is ready, the engine engages the **I/O Multiplexing** layer.
- Depending on the OS, either `asas_epoll.c` (Linux) or `wepoll.c` (Windows) is initialized. 
- The engine enters a sleep state, waiting for hardware/OS interrupts indicating network activity (a new connection, or incoming data).
- When a hardware event occurs, the I/O layer wakes up and immediately requests a node from the `Memory Subsystem` to store the incoming socket descriptor or data.

### 3. Data Processing & Packet Parsing
When data arrives in the allocated memory buffers:
- For high-level applications (like a DBMS), the data is read straight from the memory arena (`net_buf.c`).
- For low-level/raw packet applications, the data is passed to the **Wire Layer**. 
- Functions in `ipv4.c` cast the raw bytes into strict `ipv4_header_t` structs. The headers are validated by passing them to `checksum.c`. The developer can seamlessly manipulate the TTL, IP addresses, or flags directly in memory, and ask the I/O layer to inject it back into the network.

### 4. Recovery and Teardown
When a connection drops or a packet is fully processed:
- The allocated structures are instantly returned to `conn_pool.c` or the arena is reset via `asas_arena_control()`.
- Because the engine uses predefined pools and bump allocators instead of constant `malloc`/`free`, memory fragmentation is eliminated, and the engine guarantees stable performance over millions of packets.

---

## Modularity and Expansion

Because the layers are strictly separated:
- **Adding a Protocol:** You can add `tcp.c` or `udp.c` to the `wire/` folder without touching the `io/` or `memory/` logic.
- **Adding an OS/Engine:** You can add `io_uring` support for Linux by simply adding a file to the `io/` directory. The memory and platform layers will support it natively.
