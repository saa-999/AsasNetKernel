# Asas-Overflow Report: Memory subsystem (include/asas/mm, src/mm)

> **Date:** 2026-10-02
> **Trigger:** memory-pipeline step 2 (Test), restructure phase 4, Memory part: `#include` paths rewritten in `src/mm/`, `extern "C"` block added to `include/asas/mm/net_buf.h`.
> **Base:** HEAD `b06886f` plus the uncommitted diff to the six files below.
> **Mode:** Read-only. No source file was modified.
> **Previous reports:** `docs/reports/overflow-audit-2026-09-10.md` (7 findings, fix log), `docs/reports/overflow-recheck-2026-09-13.md` (no vulnerabilities).

---

## 1. Result for this change: no vulnerabilities identified

The change adds no new memory-safety issue. It also does not change the code the compiler sees.

- **Diff content:** every removed or added line in `src/mm/*.c|h` is an `#include "..."` line (18 lines out, 18 in). The 8 lines added to `net_buf.h` are `#ifdef __cplusplus` / `extern "C" {` / `}` / `#endif`, plus two blank lines. Nothing else changed.
- **Same code before and after (Linux gcc 13.3):** `gcc -E -P` output for `sys_alloc.c`, `net_buf.c` and `conn_pool.c` is **byte-identical** to the baseline files at commit `5a817b0` (`src/Memory/...`, built with `-I include`).
- **Same code before and after (mingw-w64 gcc 13):** `sys_alloc.c` and `net_buf.c` are byte-identical. `conn_pool.c` differs only by the 39 lines of wepoll declarations that `include/asas/platform.h` no longer pulls in. That removal happened in committed `b06886f`, not in this diff, and `conn_pool.c` uses none of those declarations.
- **`extern "C"` block:** the C translation units see no difference because `__cplusplus` is undefined there. In C++, the exported functions now link against the C objects. With the baseline header (no `extern "C"`), the same C++ test program fails to link (`undefined reference to 'asas_arena_create(unsigned long)'`).

The audit results from the previous reports therefore still apply. They were re-checked against the current line numbers (section 2) and the code was run under sanitizers (section 4).

---

## 2. Files and functions reviewed (current tree)

| File | Functions / macros |
|------|--------------------|
| `include/asas/mm/net_buf.h` | `asas_arena_t`, `asas_large_node_t`, `ASAS_ALIGN_MEMORY`, `ASAS_MAX_ALLOC_FROM_ARENA`, `ASAS_MEM_*` flags |
| `src/mm/net_buf.c` | `asas_arena_create`, `asas_arena_alloc`, `asas_arena_control` |
| `src/mm/sys_alloc.h` | `ASAS_TOTAL_SIZE` (both variants), mmap/VirtualAlloc flags |
| `src/mm/sys_alloc.c` | `get_os_page_size`, `asasPoolInit`, `asasPoolFree` |
| `src/mm/pool_template.h` | `get_optimal_capacity`, `ASAS_DEFINE_POOL` (`init_*`, `free_*`) |
| `src/mm/conn_pool.h` | `ip_node` / `conn_node` / `data_node` layouts, `rent_*` inlines, `ASAS_CHECK_POOL_*` |
| `src/mm/conn_pool.c` | `ASAS_DEFINE_POOL` x3, `return_conn_node`, `return_data_node`, `return_ip_node` |
| supporting | `include/asas/macro.h` (`ASAS_SIZE_MAX_SAFE`, `MTU`), `include/asas/kerror.h`, `src/core/kerror.c` |

### Checklist applied
- [x] Stack overflow / stack smashing (no stack buffers in the subsystem)
- [x] Heap / mapping overflow (bump region, large nodes, pool arrays)
- [x] Integer overflow leading to buffer overflow (`ASAS_TOTAL_SIZE`, `sizeof + capacity`, page rounding)
- [x] Off-by-one (free-list build loop, exact-fit arena boundary)
- [x] Signed/unsigned confusion and 64-bit mask widening (`~(ASAS_ARENA_ALIGNMENT - 1)`)
- [x] Narrowing casts 64 -> 32 bit (see O-1)
- [x] Pointer arithmetic bounds (`block_start + offset`, `1 + arena`, `1 + large_node`)
- [x] Struct padding / alignment (`aligned(16)` headers, node sizes)
- [x] Use-after-free, double free, invalid free (see section 3, F5 and O-2)
- [x] TOCTOU / races (error state is thread-local; see O-4)
- [x] Uninitialized reads (all `asas_arena_t` / pool fields written before use; mmap memory is zero-filled)
- [x] Dangerous functions (only `memset`, with bounded lengths)

---

## 3. Status of earlier findings (re-verified at current locations)

| # | Earlier finding | Current location | Status | Evidence in this run |
|---|-----------------|------------------|--------|----------------------|
| F1 | `ASAS_TOTAL_SIZE` multiplication overflow (CWE-190 -> CWE-122) | `src/mm/sys_alloc.h:24-32`, `src/mm/sys_alloc.c:43-46` | Resolved | `asasPoolInit(SIZE_MAX, 2)` and `asasPoolInit(2^32, 2^32)` both return NULL with `ASAS_ERR_OVERFLOW` |
| F2 | `sizeof(asas_arena_t) + initial_capacity` wrap (CWE-190) | `src/mm/net_buf.c:13-17` | Resolved | `create(SIZE_MAX-31)` returns `INVALID_ARGS`; `create(SIZE_MAX-32)` passes the guard, total = `SIZE_MAX` with no wrap, and the OS refuses it (NULL, `MMAP_FAILED`) |
| F3 | Global error state race (CWE-367) | `include/asas/kerror.h:27-41` | Resolved (thread-local) | n/a |
| F4 | `offset + aligned_size` bounds bypass (CWE-190) | `src/mm/net_buf.c:32` | Resolved | invariant `offset <= capacity` held across 4 capacities x 64 allocations |
| F5 | Weak double-free detection (CWE-415) | `src/mm/conn_pool.c:12-13, 29-34, 47-52` | Partially resolved, unchanged | sentinel-cleared double return and pool-full double return are both rejected (`ASAS_ERR_DOUBLE_FREE`, count unchanged). Still open: non-full pool + forged sentinel |
| F6 | `ASAS_MEM_FREE` combined with other flags (CWE-416) | `src/mm/net_buf.c:86-92` | Resolved (terminal `return`) | `ZERO\|ZERO_LARGE\|RESET\|RESET_LARGE\|FREE` in one call: clean under ASan |
| F7 | `asas_last_os_error` undefined (CWE-457) | `src/core/kerror.c:13` | Resolved | links; no undefined symbols |

### 64-bit calculations (manual, no Ashift)
```
F2 guard:  ASAS_SIZE_MAX_SAFE(sizeof(asas_arena_t)) = 0xFFFFFFFFFFFFFFFF - 0x20 = 0xFFFFFFFFFFFFFFDF
           max total = 0x20 + 0xFFFFFFFFFFFFFFDF = 0xFFFFFFFFFFFFFFFF  -> no wrap (fits in 64 bits)
Page rounding (get_optimal_capacity, pageSize = 0x1000, node = 32):
           max_capacity = (0xFFFFFFFFFFFFFFFF - 0xFFF) / 0x20 = 0xFFFFFFFFFFFFF000 / 0x20 = 0x07FFFFFFFFFFFF80
           max init_bytes = 0x07FFFFFFFFFFFF80 * 0x20 = 0xFFFFFFFFFFFFF000
           init_bytes + 0xFFF = 0xFFFFFFFFFFFFFFFF -> no wrap
Alignment mask: ASAS_ARENA_ALIGNMENT is int 16 -> ~(16 - 1) is int -16 -> converted to size_t
           = 0xFFFFFFFFFFFFFFF0 (sign-extended), so the upper 32 bits are kept. A 0xFFFFFFF0u
           (unsigned int) mask would have cleared them; that is not the case here.
OS-failure probes: 2^62 bytes = 0x4000000000000000 > 2^47 user VA -> mmap/VirtualAlloc must fail.
```

---

## 4. Runtime verification (this run)

Temporary harness (outside the repo), linked with `src/mm/*.c` and `src/core/kerror.c`:
- **Linux, gcc 13.3:** `-fsanitize=address,undefined -fno-sanitize-recover=all -g -O1`, `detect_leaks=1`. 53,331 checks, 0 failed, no ASan/UBSan/LSan report, exit 0. The same harness at `-O2` without sanitizers also passed.
- **Windows 11 native (mingw-w64 static exe, VirtualAlloc/VirtualFree path):** 53,329 checks, 0 failed, exit 0.
- **Sanitizer self-test:** a deliberate 1-byte heap overflow and a 16-byte leak were both reported in this environment, so the sanitizers were active.
- **Limitation:** ASan does not instrument memory returned by `mmap` or `VirtualAlloc`, so overflows inside the arena or pool mappings are not reported by ASan. The harness checked bounds explicitly instead: every returned pointer was confirmed to lie in `[block_start, block_start + capacity)`, `[pool_array, pool_array + capacity)`, or exactly `large_node + 1`, and the full aligned size was written on every allocation. Mapping leaks were checked with `/proc/self/status` VmSize: no growth over 2,000 arena cycles and 500 pool cycles.

---

## 5. Pre-existing observations (not introduced by this change; outside its scope)

These issues were already in the code at baseline `5a817b0`. The previous reports did not list them. None of them is reachable from network input inside the Memory subsystem.

### O-1: Narrowing `size_t` -> `uint32_t` for `warning_threshold`
1. **Location:** `src/mm/pool_template.h:60` (`pool->warning_threshold = optimal_capacity >> ASAS_WARN_SHIFT;`); field declared `src/mm/conn_pool.h:82, 109, 122`.
2. **Variable:** `optimal_capacity`: `size_t`, 64-bit, 8 bytes, stack. `warning_threshold`: `uint32_t`, 32-bit, 4 bytes, in the heap-allocated pool struct.
3. **Class:** Numeric truncation, CWE-197.
4. **Severity:** Low. It only affects when the low-capacity warning fires. The value is never used as a size or an index.
5. **Lifecycle:**
```
Origin    : capacity (size_t, caller) -> get_optimal_capacity -> optimal_capacity (size_t)
Mutation  : optimal_capacity >> 4            (64-bit result)
Trigger   : stored into uint32_t -> high bits dropped when optimal_capacity >= 2^36
Effect    : wrong threshold -> POOL_LOW warning early/late/never (no memory corruption)
```
6. **Calculation (manual 64-bit):** truncation starts when `optimal_capacity >> 4 > 0xFFFFFFFF`, i.e. `optimal_capacity >= 0x1000000000` (2^36 = 68,719,476,736 nodes). For `conn_node_t` (32 B) that is a 2^41-byte (2 TiB) mapping, so it is not reachable in practice. Ashift (32-bit range) for the normal cases: `Ashift ">> 4 u32 4096"` -> 256, `Ashift ">> 4 u32 128"` -> 8, `Ashift ">> 4 u32 2"` -> 0 (a 2-node `ip_node` pool never warns, which the harness confirmed).

### O-2: `return_*_node` does not check that the node belongs to the pool
1. **Location:** `src/mm/conn_pool.c:8-23`, `25-41`, `43-59`.
2. **Variable:** `node` (`conn_node_t*` / `data_node_t*` / `ip_node_t*`, 8-byte pointer from the caller); `pool->pool_array` (mmap'd array of `capacity` nodes).
3. **Class:** Release of invalid pointer / free-list poisoning, CWE-763 (can lead to CWE-416).
4. **Severity:** Low. It needs a kernel-internal caller bug (returning a foreign or interior pointer); there is no external input path. This is the same family as F5.
5. **Lifecycle:**
```
Origin    : pool A rents node a1 (still in use); a node b1 from pool B (same type) exists
Ingestion : return_conn_node(A, b1) -> b1->status != 0, A->available_count < capacity -> accepted
Mutation  : b1 linked into A's free list; A->available_count reaches capacity
Trigger   : free_connPool_t(A) passes the "all nodes returned" check -> munmap(A->pool_array)
            while a1 is still in use -> later access to a1 = use-after-unmap
```
6. **Calculation:** none; this is pointer provenance only. A range check `pool_array <= node < pool_array + capacity` plus `(node - pool_array)` stride alignment would close it.

### O-3: `asas_arena_alloc` does not check `arena` for NULL
1. **Location:** `src/mm/net_buf.c:26-32` (first dereference `arena->capacity` at L32).
2. **Variable:** `arena`: `asas_arena_t*`, 8 bytes, from the caller.
3. **Class:** NULL pointer dereference, CWE-476 (outside the overflow checklist; listed for completeness).
4. **Severity:** Low. It crashes and is not exploitable for writes. `asas_arena_control` already checks for NULL (L54).
5. **Lifecycle:** `asas_arena_create` fails -> caller ignores NULL -> `asas_arena_alloc(NULL, n)` -> read of `NULL->capacity` -> SIGSEGV.
6. **Calculation:** none.

### O-4: `get_os_page_size` cache has no synchronization
1. **Location:** `src/mm/sys_alloc.c:12-28` (`static size_t cached_page_size`).
2. **Variable:** `cached_page_size`: `size_t`, 8 bytes, static storage.
3. **Class:** Data race, CWE-362. Benign in practice because every writer stores the same value, but it is formally undefined behaviour under C11.
4. **Severity:** Informational.
5. **Lifecycle:** two threads see 0 -> both call `sysconf`/`GetSystemInfo` -> both store 4096 -> both return 4096.
6. **Calculation:** none.

---

## 6. Ashift log (32-bit values only)

| Command | Purpose | Result |
|---------|---------|--------|
| `Ashift " u32 ((4095 + 16 - 1) & ~(16 - 1))"` | `ASAS_ALIGN_MEMORY(ASAS_MAX_ALLOC_FROM_ARENA)` | 4096 |
| `Ashift " u32 ((90 + 16 - 1) & ~(16 - 1))"` | exact-fit test on a 100-byte arena | 96 |
| `Ashift " u32 ((131072 + 4096 - 1) & ~(4096 - 1))"` | page rounding, 4096 conn nodes x 32 B | 131072 |
| `Ashift " u32 ((32 + 4096 - 1) & ~(4096 - 1))"` | page rounding, 1 conn node | 4096 (-> 128 nodes) |
| `Ashift " u32 (8 + 8 + 1516 + 516)"` | `sizeof(ip_node_t)` | 2048 (runtime: 2048) |
| `Ashift " u32 (4 + 1 + 3 + 4 + 4 + 8 + 8)"` | `sizeof(conn_node_t)` on x86-64 (fd, status, pad, events, pad, 2 ptrs) | 32 (runtime: 32) |
| `Ashift "~ u32 (16 - 1)"` | 32-bit view of the alignment mask | 4294967280 (0xFFFFFFF0); the 64-bit mask was computed by hand in section 3 |
| `Ashift ">> 4 u32 4096"` / `"128"` / `"2"` | `warning_threshold` | 256 / 8 / 0 |
| `Ashift "-n 0x01 u8 0"` | `FLAG_WARNING_ISSUED` on clean flags | 0 |

*End of report.*
