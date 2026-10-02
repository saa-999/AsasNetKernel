# Asas Server Test Suite

This directory contains the automated test suite for the Asas Server project.

## Directory Structure

- `unit/`: Isolated tests for individual modules (e.g., `mem`, `epoll`, `config`).
- `bench/`: Performance benchmarks (`bench/checksum/` holds the checksum variants).
- `security/`: Tests focused on vulnerabilities, leaks, and exploits.
- `edge_cases/`: Tests for boundary conditions and malformed inputs.
- `fixtures/`: Shared test helpers, mocks, and sample data.
- Reports and audit summaries live in [`../docs/reports/`](../docs/reports/).

## Naming Convention

All test files follow the convention: `test_<module>_<scenario>.c`
Example: `test_mem_basic.c`, `test_config_overflow.c`

## Running Tests

To run the entire test suite:
```bash
make test
```

To build all tests without running:
```bash
make all
```

To clean up test binaries:
```bash
make clean
```

## Adding a New Test

1. Create a new `.c` file in the appropriate subdirectory following the naming convention.
2. Add a new target to the `tests/Makefile`.
3. Ensure the test provides a clear `PASS/FAIL` output and uses `assert()` for critical checks.
