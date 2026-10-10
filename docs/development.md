# Development Guide

This guide covers how to set up, build, test, and work on AsasNetKernel.

---

## Prerequisites

| Dependency | Purpose |
|---|---|
| GCC or Clang (C11) | Compiler. The codebase uses `_Thread_local`, `__builtin_mul_overflow`, and GCC/Clang attributes. The Makefile calls `gcc` and `gcc-ar` (for the LTO plugin). |
| GNU Make | Build system |
| Linux kernel headers | `<sys/epoll.h>`, used by the event backend on Linux |
| MinGW-w64 (Windows only) | Native, or cross-compiling with `make CROSS_COMPILE=x86_64-w64-mingw32-`. The Makefile treats any compiler whose `-dumpmachine` contains `mingw` as a Windows target. |

The project has no other dependencies: the library does not use OpenSSL, and the tests need only a POSIX system (on Windows, run them under WSL).

> **Note:** CMake is not used in this project. There is no `CMakeLists.txt`.

---

## Building

The root `Makefile` builds out of tree: objects and outputs go to `build/` (override with `O=<dir>`), never next to the sources.

| Command | Result |
|---|---|
| `make` or `make build` | `build/libasas.a` and the example `build/Alpha` (`Alpha.exe` on Windows) |
| `make lib` | `build/libasas.a` only |
| `make test` | Runs `tests/Makefile` (`make -C tests test`) |
| `make clean` | Removes the objects, the library and the example binary |
| `make CROSS_COMPILE=x86_64-w64-mingw32-` | Windows cross build |

`scripts/build.sh`, `scripts/clean.sh` and `scripts/run_tests.sh` are one-line wrappers for `make build`, `make clean` and `make test`.

### Compiler Flags

`CFLAGS = -O3 -march=native -mtune=native -flto -funroll-loops -fomit-frame-pointer -DNDEBUG -Wall`

- `-march=native` ties the binaries to the CPU of the build machine.
- `-DNDEBUG` removes `assert()`, including the 16-byte alignment check in `checksum()`.
- Library code is compiled with `-Iinclude -Isrc`. Examples are compiled with `-Iinclude` only, like any user of the library. `third_party/wepoll` is added only for the objects under `src/event/backend/`, and wepoll itself is built without project include paths.
- On a Windows target the Makefile adds `third_party/wepoll/wepoll.c` and `-lws2_32`.

`compile_flags.txt` holds the flags used by `clangd` and similar language servers for IDE integration:

```
-I./include
-I./src
-I./third_party/wepoll
```

---

## Running Tests

Tests live under `tests/` and have their own [Makefile](../tests/Makefile) and [README](../tests/README.md).

### Test Structure

| Directory | Purpose |
|---|---|
| `tests/unit/` | Unit tests for individual modules (arena, epoll, socket) |
| `tests/edge_cases/` | Edge-case and boundary-condition tests |
| `tests/security/` | Security-focused tests (release of overflow nodes) |
| `tests/bench/` | Performance benchmarks (epoll throughput; checksum variants in `tests/bench/checksum/`, run by hand) |
| `docs/reports/` | Analysis and audit reports (epoll analysis, memory-overflow audits) |

### Running

```bash
make test              # from the repository root
# or
cd tests
make all               # compile the test binaries into tests/build/
make test              # compile and run; exits non-zero if any test fails
```

`tests/Makefile` compiles the library sources once with debug info and assertions enabled and links every `.c` file under `unit/`, `edge_cases/`, `security/` and `bench/` against that build, so adding a test needs no Makefile change. A sanitizer build is one flag away: `make clean test EXTRA_CFLAGS="-fsanitize=address,undefined"`.

### Test Status

There are 17 tests: the arena (4), the event engine (11), the event-type layout check (1) and the sockets (1). The tests that were written against modules that no longer exist were removed or ported: the old `test_mem_*` tests became the `test_arena_*` tests for the current arena API, the `test_config_*` tests and their fixtures went away with the config loader (commit `5a817b0`), and `test_socket_basic` was rewritten for `init_socket()`.

Sixteen pass. `unit/test_socket_basic` fails on the current tree because of two defects in `src/net/socket.c`: `hints` in `socket_fd()` is not zero-initialised (the first `getaddrinfo` call can fail for valid input), and `p->ai_socktype` is read after `freeaddrinfo()` (UDP sockets get `listen()` called and are dropped; AddressSanitizer reports a heap-use-after-free at `socket.c:55`). With those two lines fixed on a scratch copy the whole suite passes, also under AddressSanitizer and UBSan.

No test covers the node pools, the IPv4 code or `checksum()` yet.

---

## Project Layout

See the [Architecture Overview](architecture.md) for a detailed module map and subsystem descriptions.

Key conventions:

- Public headers live in `include/asas/` and are included as `"asas/..."`. Private headers sit next to their sources in `src/` and are included by name (e.g. `"sys_alloc.h"` from `src/mm/`). A public header never includes a private one. Vendored code lives in `third_party/` and is included only by the code that wraps it (`wepoll.h` only from `src/event/backend/`).
- Platform-specific code uses `#ifdef __linux__` / `#ifdef _WIN32` / `#ifdef __APPLE__` compile-time branches — not runtime detection.
- Memory for pools and arenas goes through `sys_alloc` (`asasPoolInit` / `asasPoolFree`). Small control structures (the pool control block, the event engine, `socket_t` nodes) use `malloc`.
- Error handling uses the `ASAS_SET_ERR_AND_RETURN` / `ASAS_SET_ERR_VOID` macros from `asas/kerror.h`.
- Any change to the Memory subsystem (`include/asas/mm/`, `src/mm/`) goes through the `memory-pipeline` workflow described in `CLAUDE.md`.

---

## Code Style

- **Indentation:** 4 spaces (no tabs).
- **Naming:** `snake_case` for functions and variables. Type names use a `_t` suffix (e.g., `connPool_t`, `AsasEngine_t`).
- **Include guards:** Every header uses `#ifndef HEADER_NAME_H` / `#define HEADER_NAME_H` / `#endif`.
- **Platform-specific code:** `#ifdef _WIN32` / `__linux__` branches and direct OS, epoll or Winsock calls belong only in `src/event/backend/` and in these named OS adapter files: `include/asas/platform.h`, `include/asas/kerror.h`, `src/mm/sys_alloc.c`, `src/net/socket.c`, `src/net/protocols/ipv4.c`. Everywhere else, use the abstractions in `asas/platform.h` and `asas/compiler.h`.

---

## Not Yet Implemented

The following areas need work before the project can serve connections:

| Task | Details |
|---|---|
| Accept loop / connection management | `src/net/tcp-server/accept.c` and `accept.h` are empty |
| Event loop in the server | `examples/tcp-server/main.c` opens the sockets and then spins in `while(1){}`; it does not use the event engine or the pools |
| Unified event abstraction | `src/event/events.c` is empty |
| Windows event wrapper | `src/event/backend/asas_wepoll.c` is empty; Windows is served by `asas_epoll.c` + wepoll |
| BSD/macOS backend | `platform.h` has kqueue-style constants but there is no kqueue backend |
| Test suite | `test_socket_basic` fails until `socket.c` is fixed (see above); no tests for the node pools, IPv4 or checksum |
| Defects found by reading the source | Listed in [architecture.md](architecture.md#known-defects-found-by-reading-the-source) |
