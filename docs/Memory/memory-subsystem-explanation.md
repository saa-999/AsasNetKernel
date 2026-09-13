# Memory Subsystem

The memory subsystem is responsible for allocating, pooling, and freeing connection and data buffers quickly and efficiently. It avoids system `malloc`/`free` calls during normal operations by leveraging custom memory pools and arenas.

## Components

1. **Pools (pool_template.h & conn_pool.c)**
   The `pool_template.h` provides a macro-based generic implementation of a memory pool. Pools like `connPool_t`, `dataPool_t`, and `ipPool_t` are instantiated here. 
   - Uses a contiguous block of memory `pool_array`.
   - Nodes are linked in a singly linked list via the `next` pointer.
   - `free_head` points to the next available node.
   - Nodes are returned to the pool efficiently without releasing them to the OS.
   See [Memory Pool Architecture Diagram](pool-architecture.html).

2. **Network Buffers (net_buf.c)**
   The `net_buf.c` provides an arena allocator (`asas_arena_alloc`). 
   - Optimizes bulk allocation of small buffers.
   - Handles memory block alignment and falls back to a large block list if allocations exceed available contiguous space.
   - Supports zeroing out data securely and bulk-freeing the entire arena.
   
## Lifecycles and Data Flow

Nodes extracted from the memory pool act as active entities for handling network connections and data. Once a network connection occurs, it can utilize the arena allocator (`asas_arena_alloc`) to fulfill its temporary buffer requirements. 
See [Data Flow Diagram](data-flow-pool-buf.html).

The allocation lifecycle of any node is governed by a simple state machine to prevent double-free errors.
See [Allocation Lifecycle Diagram](allocation-lifecycle.html).
