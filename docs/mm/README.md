# Memory subsystem (`mm`)

The `mm` subsystem holds the kernel's allocators. Every block of memory comes straight from the OS (`mmap` / `VirtualAlloc`) through one page allocator, `sys_alloc`. Two allocator families sit on top of it:

- **Arena (bump) allocator** (public). An `asas_arena_t` hands out blocks aligned to `ASAS_ARENA_ALIGNMENT` (16) by bumping `offset` inside one mapping. Requests can be 1 to `ASAS_MAX_ALLOC_FROM_ARENA` (4095) bytes. If an aligned request does not fit in the remaining capacity, it gets its own mapped `asas_large_node_t`, which is linked into `large_list`. `asas_arena_control` zeroes, resets or frees the whole arena using `ASAS_MEM_*` flags. `ASAS_MEM_FREE` runs last, and after it the caller's arena pointer is dangling.
- **Fixed-size node pools** (private). `connPool_t`, `dataPool_t` and `ipPool_t` each keep a free list (`free_head`) over one mapped `pool_array`. Nodes are taken with `rent_*_node` and given back with `return_*_node`. `ASAS_DEFINE_POOL` generates the `init_*` / `free_*` functions for each pool type, and `get_optimal_capacity` rounds the capacity up to whole OS pages.

## File map

| File | Role | Visibility | Main symbols |
|---|---|---|---|
| `include/asas/mm/net_buf.h` | Arena API | public (used by `examples/tcp-server/main.c`) | `asas_arena_t`, `asas_large_node_t`, `asas_arena_create`, `asas_arena_alloc`, `asas_arena_control`, `ASAS_MEM_*`, `ASAS_MAX_ALLOC_FROM_ARENA`, `ASAS_DEFAULT_ARENA_SIZE`, `ASAS_ARENA_ALIGNMENT`, `ASAS_ALIGN_MEMORY` |
| `src/mm/net_buf.c` | Arena implementation | source | definitions of the three `asas_arena_*` functions |
| `src/mm/sys_alloc.h`, `src/mm/sys_alloc.c` | OS page allocator (`mmap` / `VirtualAlloc`) | private | `get_os_page_size`, `asasPoolInit`, `asasPoolFree`, `ASAS_TOTAL_SIZE` |
| `src/mm/pool_template.h` | Pool code generator | private | `ASAS_DEFINE_POOL`, `get_optimal_capacity` |
| `src/mm/conn_pool.h`, `src/mm/conn_pool.c` | Node pools | private | `connPool_t` / `conn_node_t`, `dataPool_t` / `data_node_t`, `ipPool_t` / `ip_node_t`, `init_*`, `free_*`, `rent_*_node`, `return_*_node` |

Today, no file outside `src/mm/` includes a private mm header. Code outside `src/mm/` uses only the arena API.

## Include rules

1. **Public headers** live under `include/asas/` and are always included by their path below `include/`, in the form `#include "asas/..."`. The build supplies `-Iinclude` (`LIBRARY_CPPFLAGS` in `Makefile`, which also adds `-Isrc`). This applies inside `src/mm/` too.
2. **Private headers** live in `src/mm/` and are included by bare file name: `"sys_alloc.h"`, `"conn_pool.h"`, `"pool_template.h"`. Quote-form lookup starts in the including file's own folder, so these headers need no `-I` flag and cannot be reached through `-I include`.
3. **A public header never includes a private one.** `net_buf.h` includes only `<stdlib.h>` and `<stdint.h>`. As a result, arena users never pull in `<windows.h>`, `<sys/mman.h>` or the pool types.
4. Project headers (`"..."`) come before system headers (`<...>`) in every mm file that has both.

For example, the include block of `src/mm/net_buf.c`:

```c
#include "asas/mm/net_buf.h"
#include "sys_alloc.h"
#include "asas/kerror.h"
#include "asas/compiler.h"
#include "asas/macro.h"

#include <string.h>
#include <stdint.h>
#include <stdlib.h>
```

## Include graph

An arrow means "includes". System headers are not shown. No arrow goes from `include/asas/` into `src/mm/`.

```mermaid
flowchart LR
    example["examples/tcp-server/main.c"]

    subgraph PUB["include/asas/ (public, via -I include)"]
        netbuf_h["mm/net_buf.h"]
        kerror["kerror.h"]
        compiler["compiler.h"]
        macro["macro.h"]
        platform["platform.h"]
    end

    subgraph PRIV["src/mm/ (private headers by bare name)"]
        netbuf_c["net_buf.c"]
        sys_c["sys_alloc.c"]
        conn_c["conn_pool.c"]
        tmpl_h["pool_template.h"]
        conn_h["conn_pool.h"]
        sys_h["sys_alloc.h"]
    end

    example --> netbuf_h
    netbuf_c --> netbuf_h & sys_h & kerror & compiler & macro
    sys_c --> sys_h & kerror & compiler
    conn_c --> tmpl_h
    tmpl_h --> conn_h & sys_h & compiler & macro & kerror
    conn_h --> compiler & kerror & platform & macro
```

Platform-specific system headers: `sys_alloc.h` pulls in `<windows.h>` on Windows, and `<unistd.h>` plus `<sys/mman.h>` on other platforms. `asas/platform.h`, which mm reaches only through `conn_pool.h`, pulls in `<sys/epoll.h>` (Linux) or `<sys/event.h>` (BSD/macOS) plus `<unistd.h>`, or `<io.h>`, `<windows.h>` and `<winsock2.h>` on Windows.

## C++ linkage

`net_buf.h` wraps its declarations in a C-linkage block:

```c
#ifdef __cplusplus
extern "C" {
#endif
/* ... */
#ifdef __cplusplus
}
#endif
```

Without this block, a C++ compiler mangles `asas_arena_create`, `asas_arena_alloc` and `asas_arena_control`, and linking against the C objects fails. A test g++ program linked with the new header and failed to link with the old one. Only the public header needs the block, because the private headers in `src/mm/` are included only by C sources. The header uses `__attribute__((aligned(...)))`, so a C++ consumer needs a compiler that accepts GCC attribute syntax (g++ or clang++).

## Known open items

These items existed before this change and were not modified by it. Details are in [asas-overflow.md](../reports/asas-overflow.md) (section 3 covers F5, section 5 covers O-1 to O-4).

| ID | Location | Issue |
|---|---|---|
| F5 | `src/mm/conn_pool.c`, `return_*_node` | Partially resolved. Double-free detection is weak: returning a node whose sentinel was cleared, or returning to a full pool, is rejected, but a forged sentinel on a non-full pool is not caught. |
| O-1 | `src/mm/pool_template.h:60` | `size_t` to `uint32_t` truncation of `warning_threshold`. It only happens at 2^36 nodes or more and affects only when the low-capacity warning fires. |
| O-2 | `src/mm/conn_pool.c`, `return_*_node` | No check that the returned node belongs to the pool. |
| O-3 | `src/mm/net_buf.c`, `asas_arena_alloc` | `arena` is not checked for NULL. `asas_arena_control` does check it. |
| O-4 | `src/mm/sys_alloc.c`, `get_os_page_size` | The page-size cache is not synchronized. This is benign because every writer stores the same value. |

Also open:

- **Layering debt.** `conn_pool.h` depends on the event layer (`asas_epoll_fd_t` from `asas/platform.h`, the `events` field of `conn_node`) and on the net layer (`MTU` from `asas/macro.h`, and `ASAS_IP_NODE_PADDING` in `ip_node` for checksum alignment). This is tracked in the architecture documentation.
- **mingw warning.** `#warning Please include winsock2.h before windows.h` comes from the include order inside `include/asas/platform.h`, not from mm code.

## History

- **Restructure, phase 4 (Memory part).** The files moved from `include/Memory/` and `src/Memory/` (commit `690f959`). The `#include` lines now follow the rules above, and `net_buf.h` gained the `extern "C"` block. No function, type, macro or include guard changed, and the preprocessed output on Linux is byte-identical to before.
