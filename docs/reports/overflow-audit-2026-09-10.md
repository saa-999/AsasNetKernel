# AsasNet Kernel — Memory Overflow Penetration Report

> **Date:** 2026-09-09  
> **Scope:** All C files under `Memory/src` and `Memory/include` (recursive), plus referenced supporting headers.  
> **Mode:** Read-Only inspection — **no code was modified.**

---

## Files & Functions Reviewed

| # | File (relative to project root) | Key Functions / Macros |
|---|--------------------------------|------------------------|
| 1 | `src/Memory/Model/Fast/Core/sys_alloc.c` | `get_os_page_size`, `asasPoolInit`, `asasPoolFree` |
| 2 | `src/Memory/Model/Fast/conn_pool.c` | `return_conn_node`, `return_data_node`, `return_ip_node` (+ `ASAS_DEFINE_POOL` instantiations for `connPool_t`, `dataPool_t`, `ipPool_t`) |
| 3 | `src/Memory/Model/Fast/net_buf.c` | `asas_arena_create`, `asas_arena_alloc`, `asas_arena_control` |
| 4 | `include/Memory/Model/Fast/Core/sys_alloc.h` | `ASAS_TOTAL_SIZE`, mmap/VirtualAlloc flag defs |
| 5 | `include/Memory/Model/Fast/conn_pool.h` | `ip_node`, `conn_node`, `data_node` structs; `rent_*` inlines; pool structs |
| 6 | `include/Memory/Model/Fast/net_buf.h` | `asas_arena_t`, `asas_large_node_t`, arena constants & `ASAS_ALIGN_MEMORY` |
| 7 | `include/Memory/pool_template.h` | `get_optimal_capacity`, `ASAS_DEFINE_POOL` macro |
| 8 | `include/macro.h` | `MTU`, `ASAS_SIZE_MAX_SAFE`, `ASAS_RESTRICT` |
| 9 | `include/compiler.h` | `LIKELY`/`UNLIKELY`, pack pragmas |
| 10 | `include/asas_kerror.h` | Error macros, global error state |
| 11 | `include/asas_platform.h` | `asas_epoll_fd_t`, platform constants |
| 12 | `src/asas_kerror.c` | Global error variable definitions |

---

## Checklist Applied

- [x] Stack buffer overflow / Stack smashing
- [x] Heap overflow / Heap corruption
- [x] Integer overflow leading to buffer overflow
- [x] Off-by-one errors (OBOE)
- [x] Signed-to-unsigned type confusion
- [x] Narrowing casts (64 → 32 bit)
- [x] Pointer arithmetic out-of-bounds
- [x] Struct padding / alignment mismatch
- [x] Use-After-Free (UAF)
- [x] Double-Free
- [x] TOCTOU (Time-Of-Check-To-Time-Of-Use)
- [x] Uninitialized memory reads
- [x] Dangerous function usage (`memcpy`, `strcpy`, `sprintf`, etc.)

---

## FINDINGS

---

### FINDING 1 — Integer Overflow in `ASAS_TOTAL_SIZE` (Multiplication Overflow)

| Field | Detail |
|-------|--------|
| **Location** | [sys_alloc.h:24](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/include/Memory/Model/Fast/Core/sys_alloc.h#L24) (macro definition) — triggered at [sys_alloc.c:42](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/Core/sys_alloc.c#L42) |
| **Variable/Buffer** | `total_size` — `size_t` (64-bit, 8 bytes on x86-64), computed via `ASAS_TOTAL_SIZE(node_size, capacity)` |
| **Vulnerability Class** | **Integer Overflow → Heap Corruption** — CWE-190 (Integer Overflow) leading to CWE-122 (Heap-based Buffer Overflow) |
| **Severity** | **Critical** — A wrapping `size_t` multiplication allocates a tiny buffer while the caller writes for the full intended capacity, destroying heap metadata and enabling arbitrary code execution. |

**Description:**

The macro is defined as:
```c
#define ASAS_TOTAL_SIZE(node_size, capacity) ((node_size) * (capacity))
```

`asasPoolInit()` calls it directly on line 42:
```c
size_t total_size = ASAS_TOTAL_SIZE(node_size, capacity);
```

Both `node_size` and `capacity` are `size_t` (64-bit unsigned). The function checks for zero values (`node_size == 0 || capacity == 0`) on line 37, **but never checks for multiplication overflow**. The `@pre` comment on line 33 explicitly delegates this responsibility to the caller:

> `@pre Caller MUST ensure that (capacity * node_size) does not overflow.`

However, **the only caller that actually guards against overflow** is the `ASAS_DEFINE_POOL` macro through `get_optimal_capacity()` (pool_template.h:18-28), which performs a division-based cap. **Other direct callers do NOT guard:**

- `asas_arena_create` at [net_buf.c:18](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/net_buf.c#L18) calls `asasPoolInit(1, total_size)` — safe because `node_size=1`, multiplication is identity.
- `asas_arena_alloc` at [net_buf.c:34](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/net_buf.c#L34) calls `asasPoolInit(1, total_large_size)` — same, safe.

**The vulnerability is latent**: any future caller or external consumer of `asasPoolInit()` that passes two non-trivially-large `size_t` values without overflow protection will trigger a tiny allocation from the OS but a massively oversized write from the pool's freelist initialization loop, corrupting the heap.

**Lifecycle Diagram:**

```
Origin ────────────────────► node_size, capacity (both size_t, 8 bytes each, from caller)
                              │
Ingestion ─────────────────► ASAS_TOTAL_SIZE(node_size, capacity) = node_size * capacity
                              │  *** NO overflow check ***
                              ▼
Mutation ──────────────────► total_size wraps modulo 2^64 → tiny value
                              │
Trigger ───────────────────► mmap(NULL, tiny_total_size, ...) → small allocation
                              │
                              ▼  pool_template.h:62-64 → freelist init loop writes
                              ▼  (optimal_capacity - 1) nodes × sizeof(NODE_TYPE)
                              ▼  past the end of the allocated region
                              ▼  ═══ HEAP CORRUPTION ═══
```

**Calculation Notes (manual 64-bit calculation):**

Worst-case example: `node_size = 0x100000002` (4 GiB + 2), `capacity = 0x100000002`.
```
0x100000002 * 0x100000002  (mod 2^64)
= 0x01_00000004_00000004  (129-bit true result)
  truncated to 64 bits → 0x00000004_00000004 = 17,179,869,188 bytes
```
An even tighter wrap: `node_size = 2`, `capacity = 0x8000000000000000`
```
2 * 0x8000000000000000 = 0x10000000000000000 (65-bit)
  mod 2^64 → 0x0 = 0
```
This would pass the `!= 0` check *before* the macro, but the result `total_size = 0` would cause mmap to fail — so this exact case is caught. However, a near-wraparound to a small positive number is exploitable.

---

### FINDING 2 — `asas_arena_create`: Addition Overflow in `sizeof(asas_arena_t) + initial_capacity`

| Field | Detail |
|-------|--------|
| **Location** | [net_buf.c:17](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/net_buf.c#L17) |
| **Variable/Buffer** | `total_size` — `size_t` (64-bit, 8 bytes), computed as `sizeof(asas_arena_t) + initial_capacity` |
| **Vulnerability Class** | **Integer Overflow → Undersized Heap Allocation** — CWE-190 / CWE-122 |
| **Severity** | **High** — Requires `initial_capacity` to be near `SIZE_MAX`, which is unlikely from normal callers but possible if the value is attacker-influenced. |

**Description:**

```c
// line 13-14: guard against addition overflow for ALIGNMENT, not for sizeof()
if(UNLIKELY(initial_capacity == 0 ||
            initial_capacity > ASAS_SIZE_MAX_SAFE(ASAS_ARENA_ALIGNMENT)))
```

`ASAS_SIZE_MAX_SAFE(ASAS_ARENA_ALIGNMENT)` = `SIZE_MAX - 16`. This guard ensures that `initial_capacity + 16` (alignment) will not overflow. **But the actual addition on line 17 adds `sizeof(asas_arena_t)`, not 16.**

`asas_arena_t` contains:
```c
size_t offset;         // 8 bytes
size_t capacity;       // 8 bytes
uint8_t *block_start;  // 8 bytes
asas_large_node_t *large_list; // 8 bytes
```
With `__attribute__((aligned(16)))`, `sizeof(asas_arena_t)` = **32 bytes** (on x86-64).

The guard allows `initial_capacity` up to `SIZE_MAX - 16`, but then line 17 computes:
```c
size_t total_size = sizeof(asas_arena_t) + initial_capacity;
//                  32                   + (SIZE_MAX - 16)
//                  = SIZE_MAX + 16 → wraps to 15
```

This allocates 15 bytes from `asasPoolInit(1, 15)`, but the arena expects to own `initial_capacity` bytes of writable space after the header. Any subsequent `asas_arena_alloc` call writes past the 15-byte allocation.

**Lifecycle Diagram:**

```
Origin ────────────────────► initial_capacity = SIZE_MAX - 16  (size_t, 8 bytes)
                              │
Guard ─────────────────────► initial_capacity > ASAS_SIZE_MAX_SAFE(16)?
                              │  SIZE_MAX - 16 > SIZE_MAX - 16 ?  → FALSE → passes
                              ▼
Mutation ──────────────────► total_size = sizeof(asas_arena_t) + initial_capacity
                              │           = 32 + (SIZE_MAX - 16) = SIZE_MAX + 16
                              │           wraps to 15 (mod 2^64)
                              ▼
Trigger ───────────────────► asasPoolInit(1, 15) → mmap(15 bytes)
                              │  arena->capacity = SIZE_MAX - 16 (huge)
                              │  arena->block_start = ptr + 32
                              ▼  asas_arena_alloc writes past allocation → ═══ HEAP CORRUPTION ═══
```

**Calculation Notes (manual 64-bit calculation):**

```
sizeof(asas_arena_t) on x86-64 with aligned(16):
  offset (size_t)      = 8
  capacity (size_t)    = 8
  block_start (ptr)    = 8
  large_list (ptr)     = 8
  Total payload        = 32, aligned to 16 → 32 bytes

Guard threshold: SIZE_MAX - 16 = 0xFFFFFFFFFFFFFFFF - 0x10 = 0xFFFFFFFFFFFFFFEF

Attack value: initial_capacity = 0xFFFFFFFFFFFFFFEF
total_size = 32 + 0xFFFFFFFFFFFFFFEF
           = 0x20 + 0xFFFFFFFFFFFFFFEF
           = 0x1000000000000000F  (65-bit)
           mod 2^64 → 0x000000000000000F = 15
```

The correct guard should be: `initial_capacity > ASAS_SIZE_MAX_SAFE(sizeof(asas_arena_t))`, i.e., `SIZE_MAX - 32`.

---

### FINDING 3 — TOCTOU / Race Condition in Global Error State

| Field | Detail |
|-------|--------|
| **Location** | [asas_kerror.h:33-35](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/include/asas_kerror.h#L33-L35) (declaration), [asas_kerror.c:17-18](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/asas_kerror.c#L17-L18) (definition) |
| **Variable/Buffer** | `asas_last_kerror` (`int8_t`, 1 byte, global), `asas_last_kerror_msg` (`const char*`, 8 bytes, global), `asas_last_os_error` (`int32_t`, 4 bytes, declared `extern` but **never defined**) |
| **Vulnerability Class** | **TOCTOU / Race Condition** — CWE-367. Also: **Linker Error (undefined symbol)** for `asas_last_os_error`. |
| **Severity** | **High** — In a multi-threaded epoll architecture, concurrent error-path execution overwrites global error state. A thread may read stale or corrupted error context, leading to incorrect control-flow decisions (e.g., treating a fatal allocation failure as success). The project's own `@TODO` comment confirms this is known but unfixed. |

**Description:**

Every error macro (`ASAS_SET_ERR_AND_RETURN`, `ASAS_SET_ERR_VOID`, `ASAS_SET_ERR_NON_RETURN`) writes to three global variables without any synchronization:

```c
asas_last_kerror = (int8_t)(err_code);
asas_last_kerror_msg = (custom_msg);
asas_last_os_error = ASAS_GET_OS_ERR();
```

On multi-core hardware with concurrent epoll worker threads, two interleaving errors produce a torn state where `asas_last_kerror` belongs to thread A but `asas_last_kerror_msg` belongs to thread B.

Additionally, `asas_last_os_error` is declared `extern int32_t` in the header but **never defined** in `asas_kerror.c` (only `asas_last_kerror` and `asas_last_kerror_msg` are defined). Every error macro writes to it, meaning the program will fail to link, or on some toolchains will write to a zero-initialized BSS location that may collide with other symbols.

**Lifecycle Diagram:**

```
Thread A ──► Pool alloc fails ──► ASAS_SET_ERR_AND_RETURN writes:
                                    asas_last_kerror = -7
                                    ┌───── context switch ─────┐
Thread B ──►─────────────────────► │ mmap fails              │
                                   │ asas_last_kerror = -3   │
                                   │ asas_last_kerror_msg =  │
                                   │   "[mmap] Fatal..."     │
                                   └───── context switch ─────┘
Thread A ──► continues writing:
               asas_last_kerror_msg = "[ASAS::init] Fatal: malloc..."
               asas_last_os_error = errno (Thread A's)

Result: asas_last_kerror = -3 (Thread B's)
        asas_last_kerror_msg = "[ASAS::init] Fatal: malloc..." (Thread A's)
        ═══ TORN ERROR STATE ═══
```

---

### FINDING 4 — `asas_arena_alloc`: Addition Overflow in Inline Capacity Check

| Field | Detail |
|-------|--------|
| **Location** | [net_buf.c:32](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/net_buf.c#L32) |
| **Variable/Buffer** | Expression `arena->offset + aligned_size` — both `size_t` (64-bit) |
| **Vulnerability Class** | **Integer Overflow → Bypass of Bounds Check** — CWE-190 |
| **Severity** | **Medium** — Requires `arena->offset` to be very large (near capacity) and `aligned_size` to be chosen such that the sum wraps below `arena->capacity`. Practical exploitability depends on attacker control over allocation sizes. |

**Description:**

```c
if(UNLIKELY(arena->offset + aligned_size > arena->capacity)){
    // fallback to large-node path
}
```

If `arena->offset + aligned_size` wraps around `2^64`, the result will be a small number that is ≤ `arena->capacity`, causing the check to pass. The subsequent write at `arena->block_start + arena->offset` then uses the pre-wrap `offset`, pointing far beyond the actual allocation.

`aligned_size` is derived from the user-supplied `size` parameter, upper-bounded by `ASAS_MAX_ALLOC_FROM_ARENA = 4095`, then aligned to 16 → max 4096. Wrap requires `arena->offset ≥ SIZE_MAX - 4096`, meaning the arena's bump pointer must already be near `SIZE_MAX`. In practice, `offset` is incremented by small aligned sizes, making it extremely difficult to reach `SIZE_MAX` — hence **Medium** severity rather than Critical.

**Lifecycle Diagram:**

```
Origin ────────────────────► arena->offset (size_t, 8 bytes) — legitimately < capacity
                              │
Ingestion ─────────────────► size from caller, capped ≤ 4095 → aligned_size ≤ 4096
                              │
Mutation ──────────────────► arena->offset + aligned_size  (if offset ≈ SIZE_MAX)
                              │  wraps to small value < capacity → check passes
                              ▼
Trigger ───────────────────► block_start + (near SIZE_MAX offset) → wild pointer
                              ═══ OUT-OF-BOUNDS WRITE ═══
```

**Calculation Notes (manual 64-bit calculation):**

```
max aligned_size = ASAS_ALIGN_MEMORY(4095) = (4095 + 15) & ~15

Ashift verification (32-bit proxy):
  Ashift " u32 ((4095 + 16 - 1) & ~(16 - 1))" → 4096  ✓

For wrap to occur:
  arena->offset + 4096 > 2^64
  arena->offset > 0xFFFFFFFFFFFFFFFF - 4096
  arena->offset > 0xFFFFFFFFFFFFEFFF

  Wrapped result: (0xFFFFFFFFFFFFEFFF + 1) + 4096 - 2^64
                = 0xFFFFFFFFFFFFF000 + 0x1000 - 2^64 = 0
  0 < capacity → check passes
```

---

### FINDING 5 — `return_conn_node` / `return_ip_node`: Weak Double-Free Detection Based on Side-Channel Heuristic

| Field | Detail |
|-------|--------|
| **Location** | [conn_pool.c:12](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/conn_pool.c#L12), [conn_pool.c:28](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/conn_pool.c#L28), [conn_pool.c:43](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/conn_pool.c#L43) |
| **Variable/Buffer** | `node->status` (`uint8_t`), `node->data` (`void*`), `node->payload_len` (`size_t`) |
| **Vulnerability Class** | **Double-Free** — CWE-415 |
| **Severity** | **Medium** — The detection relies on a payload field being zero/NULL after return, but is bypassable if the node is rented, partially written, and returned again before the sentinel field is set. |

**Description:**

Each `return_*_node` function checks a different sentinel to detect double-free:

| Function | Sentinel Check | Sentinel Cleared |
|----------|---------------|-----------------|
| `return_conn_node` | `node->status == 0` | Sets `node->status = 0` at line 21 |
| `return_data_node` | `node->data == NULL` | Sets `node->data = NULL` at line 36 |
| `return_ip_node` | `node->payload_len == 0` | Sets `node->payload_len = 0` at line 51 |

If a node is rented and the caller never initializes the sentinel field (e.g., rents an `ip_node`, fails before setting `payload_len`, then returns it), `payload_len` may already be 0 from a previous return — the double-free check fires a false positive. Conversely, if a bug path returns a node but the sentinel was set to a non-zero value by a prior partial use, the double-free check will not fire on the second return — **allowing a true double-free to proceed silently**, inserting the same node into the freelist twice and causing freelist corruption.

---

### FINDING 6 — `asas_arena_control`: Use-After-Free When `ASAS_MEM_FREE` Is Combined With Other Flags

| Field | Detail |
|-------|--------|
| **Location** | [net_buf.c:53-79](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/Memory/Model/Fast/net_buf.c#L53-L79) |
| **Variable/Buffer** | `arena` — `asas_arena_t*` (heap-allocated, 32 bytes on x86-64) |
| **Vulnerability Class** | **Use-After-Free** — CWE-416 |
| **Severity** | **Medium** — Exploitable if caller invokes `asas_arena_control(ASAS_MEM_ZERO | ASAS_MEM_FREE, arena)` or `asas_arena_control(ASAS_MEM_RESET | ASAS_MEM_FREE, arena)` in a single call. |

**Description:**

The function processes flags sequentially without early-exit:

```c
if (flags & ASAS_MEM_ZERO) {           // line 56 — reads arena->offset, arena->block_start
    memset(arena->block_start, 0, arena->offset);
}
if (flags & ASAS_MEM_RESET) {          // line 61 — writes arena->offset
    arena->offset = 0;
}
if ((flags & ASAS_MEM_FREE_LARGE) || (flags & ASAS_MEM_FREE)) {  // line 64
    // frees large nodes, reads arena->large_list
}
if (flags & ASAS_MEM_FREE) {           // line 76 — frees arena itself
    asasPoolFree((void*)arena, total_size);
}
```

If a caller passes `flags = ASAS_MEM_ZERO | ASAS_MEM_RESET | ASAS_MEM_FREE`:
1. Line 56: `memset(arena->block_start, ...)` — OK, arena is live.
2. Line 61: `arena->offset = 0` — OK.
3. Line 76: `asasPoolFree(arena, ...)` — arena is freed.
4. **Function returns normally** — caller's `arena` pointer is now dangling.

This is not a UAF *within* the function itself (all arena reads happen before the free), but the function does **not nullify the caller's pointer** or prevent subsequent use. Furthermore, if new flag values are added in the future that read `arena` fields after the `ASAS_MEM_FREE` block, they would dereference freed memory within the same call.

**Lifecycle Diagram:**

```
Origin ────────────────────► arena (heap ptr, 8 bytes, allocated via asasPoolInit)
                              │
Ingestion ─────────────────► flags = ASAS_MEM_ZERO | ASAS_MEM_FREE
                              │
Mutation ──────────────────► memset(arena->block_start, 0, offset)  — reads live arena
                              │
Trigger ───────────────────► asasPoolFree(arena, total_size)        — arena freed
                              │  arena pointer becomes dangling in caller
                              ▼  Any subsequent access → ═══ USE-AFTER-FREE ═══
```

---

### FINDING 7 — Missing Definition of `asas_last_os_error` (Undefined Symbol)

| Field | Detail |
|-------|--------|
| **Location** | Declared at [asas_kerror.h:35](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/include/asas_kerror.h#L35), **never defined** in [asas_kerror.c](file:///mnt/c/Users/sa3od/Desktop/server/net_kernel/AsasNet/NetCore_v2/AsasNetKernel/src/asas_kerror.c) |
| **Variable/Buffer** | `asas_last_os_error` — `int32_t`, global, 4 bytes |
| **Vulnerability Class** | **Uninitialized Memory / Linker Undefined Behavior** — CWE-457 (Use of Uninitialized Variable) |
| **Severity** | **Low** — On most toolchains this causes a link error. On others, the symbol resolves to BSS (zero-initialized) but may silently alias other storage, causing stale reads. |

**Description:**

The header declares:
```c
extern int32_t asas_last_os_error;
```

But `asas_kerror.c` only defines:
```c
int8_t asas_last_kerror = ASAS_SUCCESS;
const char* asas_last_kerror_msg = "Success";
// asas_last_os_error ← MISSING
```

Every error macro writes to `asas_last_os_error`. If the linker resolves this as a common symbol (zero-initialized), the write succeeds but the value is never meaningfully consumed with a known initialization state.

---

## Summary Table

| # | Severity | Class | Location | CWE | Status |
|---|----------|-------|----------|-----|--------|
| 1 | **Critical** | Integer Overflow → Heap Corruption | `sys_alloc.h:24` / `sys_alloc.c:42` | CWE-190 → CWE-122 | **Resolved** (2026-09-10) |
| 2 | **High** | Addition Overflow → Undersized Alloc | `net_buf.c:17` | CWE-190 → CWE-122 | **Resolved** (2026-09-10) |
| 3 | **High** | TOCTOU / Race Condition (Global Error State) | `asas_kerror.h:33-35` / `asas_kerror.c:17-18` | CWE-367 | **Resolved** (2026-09-10) |
| 4 | **Medium** | Integer Overflow → Bounds Check Bypass | `net_buf.c:32` | CWE-190 | **Resolved** (2026-09-10) |
| 5 | **Medium** | Double-Free (Weak Detection) | `conn_pool.c:12,28,43` | CWE-415 | **Partially Resolved** (2026-09-10) |
| 6 | **Medium** | Use-After-Free (Flag Combination) | `net_buf.c:53-79` | CWE-416 | **Resolved** (2026-09-10) |
| 7 | **Low** | Undefined Symbol / Uninitialized Read | `asas_kerror.h:35` | CWE-457 | **Resolved** (2026-09-10) |

---

## Fix Log (2026-09-10)

| # | Fix Applied | Compiler Verified |
|---|-------------|-------------------|
| 1 | `ASAS_TOTAL_SIZE` changed to 3-arg `__builtin_mul_overflow` with MSVC fallback; `asasPoolInit` checks result; `pool_template.h` call site updated | `gcc -Wall -Wextra -Wpedantic -std=c11` ✓ |
| 2 | Guard changed from `ASAS_SIZE_MAX_SAFE(ASAS_ARENA_ALIGNMENT)` → `ASAS_SIZE_MAX_SAFE(sizeof(asas_arena_t))` | ✓ |
| 3 | Added `ASAS_THREAD_LOCAL` macro; all 3 error globals now `_Thread_local`/`__thread`/`__declspec(thread)` | ✓ |
| 4 | Bounds check rewritten from `offset + aligned_size > capacity` → `aligned_size > capacity - offset` | ✓ |
| 5 | Added `available_count >= capacity` guard in all 3 return functions; sentinel checks preserved as defense-in-depth. **Remaining limitation:** non-full-pool double-free with non-zero sentinel can still bypass detection. | ✓ |
| 6 | Added `return;` after `asasPoolFree` in `ASAS_MEM_FREE` path; `@warning` added to doc comment | ✓ |
| 7 | Added `int32_t asas_last_os_error = 0;` definition in `asas_kerror.c` (also now `ASAS_THREAD_LOCAL` via Finding 3) | ✓ |

---

## Ashift Tool Verification Log

| Command | Purpose | Result |
|---------|---------|--------|
| `Ashift " u32 ((4095 + 16 - 1) & ~(16 - 1))"` | Verify `ASAS_ALIGN_MEMORY(4095)` | `4096` ✓ |
| `Ashift ">> 4 u32 4096"` | Verify `warning_threshold` for default capacity | `256` ✓ |
| `Ashift "~ u32 (16 - 1)"` | Verify alignment mask `~(16-1)` | `4294967280` (0xFFFFFFF0) ✓ |
| `Ashift " u32 (1516 + 516)"` | Verify `ip_node` buffer region size (MTU + padding) | `2032` ✓ |
| `Ashift "-n 0x01 u8 0"` | Verify `FLAG_WARNING_ISSUED` check on clean status | `0` ✓ |

All 64-bit overflow calculations were performed manually and documented inline per the 64-bit limitation policy.

---

*End of report.*

