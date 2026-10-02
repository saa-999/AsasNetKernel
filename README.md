# AsasNetKernel

A low-level C networking kernel providing custom memory allocators, an event-driven I/O layer, raw IPv4 packet construction, HTTP request parsing, and OpenSSL/TLS wrappers. Designed as the core layer for the AsasNet server project.

## Table of Contents

- [Background](#background)
- [Features](#features)
- [Project Structure](#project-structure)
- [Install](#install)
- [Usage](#usage)
- [Security](#security)
- [Third-party notices](#third-party-notices)
- [Contributing](#contributing)

## Background

AsasNetKernel is the networking core of the AsasNet project. It provides direct control over network primitives — socket management, protocol-level packet construction, memory pooling, and event-driven I/O — without relying on higher-level abstractions. The project targets Linux as its primary platform, with partial Windows support via platform abstraction headers and the wepoll library.

This is an active work-in-progress. Several subsystems (connection management, the Windows event model, and the unified server entry point) are still under development.

## Features

**Implemented and verified in the current codebase:**

- **Custom memory pool allocator** — Page-aligned slab pools via `mmap`/`VirtualAlloc` with a generic `ASAS_DEFINE_POOL` macro for type-safe pool generation. Includes connection pools, data pools, and IP buffer pools.
- **Arena (bump) allocator** — `asas_arena_t` provides fast bump allocation with 16-byte alignment and automatic fallback to a large-node linked list for oversized requests.
- **Linux epoll wrapper** — `AsasEngine_t` wraps `epoll_create1`/`epoll_ctl`/`epoll_wait` behind a platform-neutral API (`asas_create`, `asas_control`, `asas_wait`, `asas_destroy`).
- **Raw IPv4 header construction and parsing** — `build_ipv4_header()` and `asas_ipv4_rcv()` for building and decoding packed 20-byte IPv4 headers, with a fast lookup-table-based IP-to-string converter.
- **Internet checksum** — `checksum()` implementing the RFC 1071 one's-complement checksum used in IP/TCP/UDP headers.
- **HTTP request parser** — `parse_http_request()` extracts method, path, version, headers, and body from raw HTTP/1.x requests.
- **OpenSSL/TLS wrappers** — `init_openssl()`, `create_context()`, `configure_ssl_context()`, and `create_ssl_client()` for TLS server setup using OpenSSL.
- **Configuration loader** — `asas_config_load()` for reading key-value configuration files.
- **Structured error handling** — Thread-local error state with 21 error codes, OS error capture (`errno`/`GetLastError()`), and diagnostic macros.
- **Cross-platform foundation** — Platform abstraction headers (`include/asas/platform.h`, `include/asas/compiler.h`, `src/mm/sys_alloc.h`) with compile-time branches for Linux, BSD/macOS, and Windows.

**In progress / not yet implemented:**

- Connection session management (`asas_connection.c` — currently empty)
- Windows event model (`src/event/backend/asas_wepoll.c` — currently empty)
- Unified event abstraction (`src/event/events.c` — currently empty)
- Server entry point (`examples/tcp-server/main.c` — currently a stub)

## Project Structure

| Directory | Contents |
|---|---|
| `include/asas/` | Public C headers — memory subsystem (`mm/`), event layer (`event/`), networking (`net/`), protocol handling (`net/protocols/`), and top-level config/error/platform/compiler headers. |
| `src/` | Implementation files and private headers: `core/`, `mm/`, `event/` (backends in `event/backend/`), `net/` (protocols in `net/protocols/`). |
| `third_party/wepoll/` | Vendored [wepoll](https://github.com/piscisaureus/wepoll) (epoll for Windows), unmodified. See [Third-party notices](#third-party-notices). |
| `examples/` | Programs built on the library (`examples/tcp-server/`). |
| `tests/` | Unit, edge-case and security tests, plus benchmarks in `tests/bench/`, with a dedicated `Makefile`. See [`tests/README.md`](tests/README.md). |
| `scripts/` | Shell scripts for building (`build.sh`), cleaning (`clean.sh`), and running tests (`run_tests.sh`). |
| `docs/` | Project documentation — [API reference](docs/api.md), [architecture overview](docs/architecture.md), [development guide](docs/development.md). |
| `docs/reports/` | Analysis and memory-safety audit reports from the `check-overflow` / `fix-overflow` workflow. |

## Install

### Prerequisites

- GCC (or Clang) with C11 support
- GNU Make
- OpenSSL development headers (`libssl-dev` / `openssl-devel`)
- Linux kernel headers (for epoll)

### Build

> **Note:** The build system is currently under construction. There is no root `Makefile` yet — the shell scripts in `scripts/` reference one but it does not exist. Once a root Makefile is in place:

```bash
./scripts/build.sh    # runs: make build
./scripts/clean.sh    # runs: make clean
```

### Tests

```bash
cd tests
make all              # compile all test binaries
make test             # compile and run
```

> **Known issue:** The `tests/Makefile` currently references source paths that have moved (`../src/net/asas_epoll.c` should be `../src/event/backend/asas_epoll.c`). Tests will not compile until this is corrected.

## Security

AsasNetKernel is a security-relevant project operating at the network and memory-management layer. A formal memory-safety audit has been conducted via the `check-overflow` / `fix-overflow` workflow — see the [full report](docs/reports/overflow-audit-2026-09-10.md).

Of the 7 findings in that report, 6 have been patched. **One finding (Finding 5 — double-free heuristic in pool return functions) is partially resolved** — a runtime guard was added but the mitigation is heuristic rather than definitive.

For vulnerability reporting guidelines, see [SECURITY.md](SECURITY.md).

## Third-party notices

AsasNetKernel includes the following third-party code, unmodified:

| Component | Location | License |
|---|---|---|
| [wepoll](https://github.com/piscisaureus/wepoll) — epoll for Windows. Copyright 2012-2020, Bert Belder. | `third_party/wepoll/` (`wepoll.c`, `wepoll.h`) | BSD 2-Clause — see [`third_party/wepoll/LICENSE`](third_party/wepoll/LICENSE) |

wepoll is compiled only for Windows targets. Its license requires that any redistribution in binary form (for example a `libasas.a` or DLL built for Windows) reproduce its copyright notice, list of conditions and disclaimer in the documentation or other materials shipped with it.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for development setup, branch naming, commit message format, and pull request process.

## Applications Developed Using This Kernel

*None listed yet.*
