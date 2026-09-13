# Memory Subsystem Explanation: Data Lifecycle

## Overview
The AsasNetKernel memory subsystem relies on two fundamental paradigms combined for speed and safety:
1. **Pre-allocated Object Pools (`connPool_t`, `dataPool_t`, `ipPool_t`)** for fixed-size structs like connection tracking nodes.
2. **Arena (Bump) Allocator (`asas_arena_t`)** for variable-size payload buffers tied to the request lifecycle.

## The Data Lifecycle Step-by-Step

### 1. Connection Acceptance (Renting from Pool)
When a new connection arrives via epoll, the subsystem issues a `rent_conn_node()` request to the `connPool_t`.
- **State Check:** If `available_count == 0`, a fatal starvation error `ASAS_ERR_POOL_EMPTY` is raised, and the connection is dropped.
- **Threshold Check:** If `available_count <= warning_threshold`, the `FLAG_WARNING_ISSUED` status is flagged, signaling high memory pressure.
- **Node Acquired:** A `conn_node_t` is dequeued from the `free_head`, unlinked, and marked active. Its `fd` and epoll `events` are populated.

### 2. Data Arrival & Arena Allocation
When data begins flowing over the active connection:
- A `data_node_t` is rented from the `dataPool_t` via `rent_data_node()`.
- The actual payload requires variable memory. An `asas_arena_alloc()` call provisions a block from the bump allocator (`asas_arena_t`).
  - If the requested size is <= `ASAS_MAX_ALLOC_FROM_ARENA` and fits in the current block, the bump pointer (`offset`) simply advances.
  - If it exceeds capacity, a fallback `asas_large_node_t` is dynamically linked to the arena's `large_list`.
- The `data_node_t->data` pointer is linked to this arena block, and the `conn_node_t->data_link` is pointed to the `data_node_t`.

### 3. Teardown and Recovery (Returning Nodes)
Once the connection terminates or the data is fully processed:
- **Arena Reset:** `asas_arena_control()` is called with `ASAS_MEM_RESET` (or `ASAS_MEM_FREE`). This instantly reclaims all memory in the bump block by resetting the `offset` to 0, and freeing any chained `large_list` nodes.
- **Pool Return:** Nodes are recycled using `return_data_node()` and `return_conn_node()`.
  - The node properties (`fd`, `status`, `events`, pointers) are zeroed/nulled to prevent use-after-free bugs.
  - The node is pushed back onto the `free_head`.
  - **Recovery Check:** If the pool previously triggered a low-memory warning, returning nodes may push `available_count` above `warning_threshold`. If so, the `FLAG_WARNING_ISSUED` flag is cleared, emitting a recovery signal (`ASAS_ERR_POOL_RECOVERED`).

## Safety Measures
- **Double-Free Protection:** Returning nodes undergo checks (`node->status == 0` or `available_count >= capacity`) to crash safely if a double-free is detected.
- **Alignment:** Nodes and arenas rely on strict architecture-specific alignment macros (`ASAS_NODE_ALIGN`, `ASAS_ARENA_ALIGNMENT`) to ensure hardware sympathetic access patterns without faults.
