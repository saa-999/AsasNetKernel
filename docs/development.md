# Development Guide

This guide covers how to set up, build, test, and work on AsasNetKernel.

---

## Prerequisites

| Dependency | Purpose |
|---|---|
| GCC or Clang (C11) | Compiler — the codebase uses `_Thread_local`, `__builtin_mul_overflow`, and GCC/Clang attributes |
| GNU Make | Build system |
| OpenSSL dev headers | Required by `encryption.h` / `encryption.c` (`libssl-dev` on Debian/Ubuntu, `openssl-devel` on Fedora) |
| Linux kernel headers | Required for `<sys/epoll.h>` (the epoll subsystem) |

> **Note:** Despite what some older documentation may have stated, **CMake is not used** in this project. There is no `CMakeLists.txt`. The build system uses Make and shell scripts.

---

## Building

### Current Status

> **Warning:** The build system is under construction. There is **no root `Makefile`** yet. The scripts in `scripts/` (`build.sh`, `clean.sh`, `run_tests.sh`) each call `make` with a target (`build`, `clean`, `test`), but without a root Makefile they will fail.

Once a root Makefile is in place, the intended workflow is:

```bash
./scripts/build.sh       # compiles the project
./scripts/clean.sh       # removes build artifacts
```

### Compiler Flags

The file `compile_flags.txt` contains flags used by `clangd` and similar language servers for IDE integration:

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
| `tests/unit/` | Unit tests for individual modules (epoll, memory, socket, config, checksum) |
| `tests/edge_cases/` | Edge-case and boundary-condition tests (malformed config, null epoll, memory exhaustion, max events) |
| `tests/security/` | Security-focused tests (buffer overflow, memory leaks, reset-leak) |
| `tests/bench/` | Performance benchmarks (epoll throughput; checksum variants in `tests/bench/checksum/`) |
| `tests/fixtures/` | Shared test data — config files, TLS certificates, helper functions |
| `docs/reports/` | Analysis and audit reports (epoll analysis, memory-overflow audits) |

### Running

```bash
cd tests
make all       # compile all test binaries
make test      # compile and run
```

### Known Issues With the Test Build

> **Warning:** The `tests/Makefile` has path errors that prevent compilation:
> 1. It references `../src/net/asas_epoll.c` — the actual path is `../src/event/backend/asas_epoll.c`.
> 2. It references a `performance/` directory — the actual path is `bench/`.
> 3. Some unit tests include `"mem.h"` and call `asmem()`, which do not exist in the current codebase.

---

## Project Layout

See the [Architecture Overview](architecture.md) for a detailed module map and subsystem descriptions.

Key conventions:

- Public headers live in `include/asas/` and are included as `"asas/..."`. Private headers sit next to their sources in `src/` and are included by name (e.g. `"sys_alloc.h"` from `src/mm/`). A public header never includes a private one. Vendored code lives in `third_party/` and is included only by the code that wraps it (`wepoll.h` only from `src/event/backend/`).
- Platform-specific code uses `#ifdef __linux__` / `#ifdef _WIN32` / `#ifdef __APPLE__` compile-time branches — not runtime detection.
- Memory allocation goes through `sys_alloc` (never raw `malloc` for pool/arena memory).
- Error handling uses the `ASAS_SET_ERR_AND_RETURN` / `ASAS_SET_ERR_VOID` macros from `asas/kerror.h`.

---

## Code Style

- **Indentation:** 4 spaces (no tabs).
- **Naming:** `snake_case` for functions and variables. Type names use `PascalCase_t` suffix (e.g., `connPool_t`, `AsasEngine_t`).
- **Include guards:** Every header uses `#ifndef HEADER_NAME_H` / `#define HEADER_NAME_H` / `#endif`.
- **Platform-specific code:** `#ifdef _WIN32` / `__linux__` branches and direct OS, epoll or Winsock calls belong only in `src/event/backend/` and in these named OS adapter files: `include/asas/platform.h`, `include/asas/kerror.h`, `src/mm/sys_alloc.c`, `src/net/socket.c`, `src/net/protocols/ipv4.c`. Everywhere else, use the abstractions in `asas/platform.h` and `asas/compiler.h`.

---

## Not Yet Implemented

The following areas need work before the project reaches a functional state:

| Task | Details |
|---|---|
| Root Makefile | No root build file exists; `scripts/*.sh` depend on one |
| Connection management | `src/net/asas_connection.c` is empty |
| Windows event wrapper | `src/event/backend/asas_wepoll.c` is empty |
| Unified event abstraction | `src/event/events.c` is empty |
| Server entry point | `examples/tcp-server/main.c` only queries page size and exits |
| Test Makefile paths | Source paths and directory names need updating |
