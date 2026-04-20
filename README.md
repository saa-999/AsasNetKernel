# Asas Server

A lightweight C server project.

## Project Structure

- `bin/`: Compiled executable binaries.
- `certs/`: SSL/TLS certificates and private keys.
- `config/`: Configuration files (e.g., `setting.conf`).
- `include/`: Public header files.
    - `net/`: Network-related headers.
- `src/`: Source code files.
    - `net/`: Network implementation.
- `Makefile`: Build system.
- `README.md`: This file.

## Building and Running

To build the project:
```bash
make
```

To run the server:
```bash
make run
```

To clean build artifacts:
```bash
make clean
```
