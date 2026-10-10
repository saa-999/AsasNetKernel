# AsasNetKernel

A low-level C networking kernel providing custom memory allocators, an epoll-based event layer (wepoll on Windows), TCP/UDP listening-socket setup, and raw IPv4 header construction and parsing. Designed as the core layer for the AsasNet server project.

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

This is an active work-in-progress. The building blocks exist (memory pools, event engine, listening sockets, IPv4 parsing), but they are not yet wired into a running server: connection management and the event loop are still to be written.

## Features

**Implemented and verified in the current codebase:**

- **Custom memory pool allocator** — Page-aligned slab pools via `mmap`/`VirtualAlloc` with a generic `ASAS_DEFINE_POOL` macro for type-safe pool generation. Includes connection pools, data pools, and IP buffer pools, each with a freelist, a double-free guard, and a low-water warning.
- **Arena (bump) allocator** — `asas_arena_t` provides fast bump allocation with 16-byte alignment and automatic fallback to a large-node linked list when the arena is full.
- **epoll event engine** — `AsasEngine_t` wraps `epoll_create1`/`epoll_ctl`/`epoll_wait` behind a platform-neutral API (`asas_create`, `asas_control`, `asas_wait`, `asas_destroy`). One backend (`asas_epoll.c`) serves Linux natively and Windows through the vendored wepoll.
- **Listening sockets** — `init_socket()` opens non-blocking TCP and UDP sockets for any number of ports, IPv4, IPv6 or both (dual-stack), from a `config_t` built by the example's command-line parser.
- **Raw IPv4 header construction and parsing** — `build_ipv4_header()` and `asas_ipv4_rcv()` for building and validating packed 20-byte IPv4 headers, with a fast lookup-table-based IP-to-string converter.
- **Internet checksum** — `checksum()` implementing the RFC 1071 one's-complement checksum used in IP/TCP/UDP headers.
- **Structured error handling** — Thread-local error state with 25 error codes, OS error capture (`errno`/`GetLastError()`), and diagnostic macros.
- **Cross-platform foundation** — Platform abstraction headers (`include/asas/platform.h`, `include/asas/compiler.h`, `src/mm/sys_alloc.h`) with compile-time branches for Linux, BSD/macOS, and Windows.

**In progress / not yet implemented:**

- Connection management and the accept loop (`src/net/tcp-server/accept.c` and `accept.h` — currently empty)
- Event loop in the server (`examples/tcp-server/main.c` opens the sockets and then spins in `while(1){}`; it does not use the event engine or the pools yet)
- Placeholders: `src/event/events.c` and `src/event/backend/asas_wepoll.c` are empty (Windows runs through `asas_epoll.c` and wepoll)
- A kqueue backend for BSD/macOS

The HTTP parser, the OpenSSL/TLS wrappers and the configuration loader that earlier versions of this file listed were removed from the tree in commit `5a817b0`.

## Project Structure

| Directory | Contents |
|---|---|
| `include/asas/` | Public C headers — memory subsystem (`mm/`), event layer (`event/`), networking (`net/`), protocol handling (`net/protocols/`), and top-level error/platform/compiler/macro headers. |
| `src/` | Implementation files and private headers: `core/`, `mm/`, `event/` (backends in `event/backend/`), `net/` (protocols in `net/protocols/`). |
| `third_party/wepoll/` | Vendored [wepoll](https://github.com/piscisaureus/wepoll) (epoll for Windows), unmodified. See [Third-party notices](#third-party-notices). |
| `examples/` | Programs built on the library (`examples/tcp-server/`). |
| `tests/` | Unit, edge-case and security tests, plus benchmarks in `tests/bench/`, with a dedicated `Makefile`. See [`tests/README.md`](tests/README.md). |
| `scripts/` | Shell scripts for building (`build.sh`), cleaning (`clean.sh`), and running tests (`run_tests.sh`). |
| `docs/` | Project documentation — [API reference](docs/api.md), [architecture overview](docs/architecture.md), [development guide](docs/development.md). |
| `docs/reports/` | Analysis and memory-safety audit reports from the `check-overflow` / `fix-overflow` workflow. |

## Install

### Prerequisites

- GCC (or Clang) with C11 support, and `gcc-ar` (the Makefile builds with `-flto`)
- GNU Make
- Linux kernel headers (for epoll), or MinGW-w64 for a Windows build

No other dependencies are needed. The tests need a POSIX system (WSL on Windows).

### Build

The root `Makefile` builds out of tree into `build/`:

```bash
make                  # build/libasas.a and the example build/Alpha
make lib              # build/libasas.a only
make clean            # remove what the Makefile built
make CROSS_COMPILE=x86_64-w64-mingw32-    # Windows cross build
```

`scripts/build.sh`, `scripts/clean.sh` and `scripts/run_tests.sh` are one-line wrappers around `make build`, `make clean` and `make test`. See the [development guide](docs/development.md) for the compiler flags.

### Tests

```bash
make test             # from the repository root
# or
cd tests
make all              # compile the test binaries into tests/build/
make test             # compile and run
```

> **Note:** All 17 tests build and 16 pass. `unit/test_socket_basic` currently fails because of two defects in `src/net/socket.c` (an uninitialised `addrinfo` hints struct and a use-after-free after `freeaddrinfo`); see [Test Status](docs/development.md#test-status).

## Usage

The example server opens listening sockets from command-line flags and then idles (the accept loop is not written yet):

```bash
build/Alpha -tcp --port 8080 --port 9090 -udp --port 5353 -v4 0.0.0.0
```

| Flag | Meaning |
|---|---|
| `-tcp` / `-udp` | Protocol of the `--port` entries that follow (default TCP) |
| `--port N` | Add a port to listen on (repeatable) |
| `-v4 IP` / `-v6 IP` | Bind to a specific IPv4 / IPv6 address |
| `-any_ip` | Bind the wildcard address (IPv4 and IPv6) |

For the library API see [docs/api.md](docs/api.md); for how the pieces fit together see [docs/architecture.md](docs/architecture.md).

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
