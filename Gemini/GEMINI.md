# Asas Server - Project Instructions

## Project Overview
Asas Server is a high-performance, event-driven server written in C, specifically optimized for Linux using the `epoll` system call. It features a custom memory pool allocator to minimize fragmentation and overhead, and a modular architecture for networking, protocol handling, and configuration management.

### Core Technologies
- **Language:** C (C99/C11 standards)
- **I/O Multiplexing:** Linux `epoll`
- **Build Systems:** CMake (primary), Makefile (convenience wrapper)
- **Memory Management:** Custom pool-based allocator (`src/mem.c`)
- **Testing:** Comprehensive suite in `tests/` using a custom test runner/Makefile.

## Project Structure
- `src/`: Core implementation files.
  - `net/`: Networking layer (epoll, connections).
  - `main.c`: Server entry point.
- `include/`: Public headers mirroring the `src/` structure.
- `tests/`: Multi-tiered testing suite (unit, integration, security, edge cases).
- `docs/`: Architectural and API documentation.
- `scripts/`: Helper scripts for building and cleaning.

## Building and Running

### Build Commands
- **Production Build:** `make build` (delegates to `cmake -B build -DCMAKE_BUILD_TYPE=Release`)
- **Debug Build:** `make debug` (delegates to `cmake -B build -DCMAKE_BUILD_TYPE=Debug`)
- **Clean:** `make clean`

### Testing
- **Run All Tests:** `make test`
- **Test Reports:** Located in `tests/reports/` after execution.

## Development Conventions

### Coding Style
- **Indentation:** 4 spaces.
- **Naming:** `snake_case` for functions and variables.
- **Type Definitions:** Custom types often suffixed with `_t` or using CamelCase for engine structs (e.g., `AsasEpollEngine`).
- **Header Guards:** Mandatory for all `.h` files.

### Git Workflow
- **Branching:** Use prefixes like `feat/`, `fix/`, `refactor/`, or `docs/`.
- **Commits:** Follow [Conventional Commits](https://www.conventionalcommits.org/) (e.g., `feat(mem): add aligned allocation support`).

### Architectural Principles
- **Memory Safety:** Prefer the custom memory pool (`asmem_alloc`) over direct `malloc` calls for per-request data.
- **Non-blocking I/O:** All network operations must be non-blocking and integrated with the epoll event loop.
- **Surgical Updates:** When modifying core modules like `mem.c` or `asas_epoll.c`, ensure no regressions in alignment or event dispatching logic.

## Key Files to Reference
- `docs/architecture.md`: High-level system design.
- `include/mem.h`: Memory pool API.
- `include/net/asas_epoll.h`: Event loop API.
- `CONTRIBUTING.md`: Detailed contribution guidelines.
