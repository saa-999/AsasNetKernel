# Asas Server

A high-performance, event-driven server built in C using Linux epoll.

## Features
- Custom memory pool allocator for reduced malloc overhead
- epoll-based non-blocking I/O event loop
- Modular architecture with clean separation of concerns

## Requirements
- Linux (kernel 2.6.17+)
- GCC 9+ or Clang 10+
- CMake 3.16+
- Valgrind (optional, for memory testing)

## Building

### Using CMake
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Using Make
```bash
make
```

## Running Tests
```bash
make test
# or
cd tests && make test
```

## Project Structure
```text
asas-server/
├── src/                          # All C source files
│   ├── net/                      # Networking layer sources
│   ├── mem.c                     # Memory management
│   ├── main.c                    # Entry point
│   └── *.c                       # Other server modules
├── include/                      # All header files
│   ├── net/                      # Networking layer headers
│   └── *.h                       # Other module headers
├── tests/                        # Test suite
│   ├── unit/
│   ├── integration/
│   ├── security/
│   ├── edge_cases/
│   ├── fixtures/
│   ├── reports/
│   └── Makefile
├── docs/                         # Documentation
├── scripts/                      # Build and utility scripts
├── .github/                      # GitHub configuration
├── CMakeLists.txt                # Primary build system
├── Makefile                      # Convenience make targets
├── .gitignore                    # Git ignore rules
├── .gitattributes                # Git file attributes
├── README.md                     # Project homepage
├── CHANGELOG.md                  # Version history
├── CONTRIBUTING.md               # Contribution guidelines
└── LICENSE                       # Project license
```

## License
MIT License
