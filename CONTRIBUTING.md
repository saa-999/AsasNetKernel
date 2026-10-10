# Contributing to AsasNetKernel

Thank you for considering contributing to AsasNetKernel.

## Development Setup

1. Install requirements: `gcc` (or `clang`) with `gcc-ar`, and `make`. The tests need a POSIX system (WSL on Windows).
2. Clone the repository.
3. Build the project with `make` from the repository root (or `scripts/build.sh`). Output goes to `build/`; see the [development guide](docs/development.md#building).
4. Run tests: `make test` (or `cd tests && make test`). One test currently fails because of a known defect in `src/net/socket.c`; see [Test Status](docs/development.md#test-status).

> **Note:** Changes to the Memory subsystem (`include/asas/mm/`, `src/mm/`) follow the `memory-pipeline` workflow described in `CLAUDE.md`.

## Branch Naming Convention
- `fix/<issue>` for bug fixes
- `feat/<feature>` for new features
- `refactor/<module>` for code refactoring
- `docs/<subject>` for documentation changes

## Commit Message Format
We use Conventional Commits:
`<type>(<scope>): <short summary>`

Types: `feat`, `fix`, `docs`, `style`, `refactor`, `test`, `chore`.

## Pull Request Process
1. Ensure all tests pass.
2. Update documentation if you've changed the API or architecture.
3. Submit the PR with a clear description of changes.

## Code Style
- Follow the existing C style in the project.
- Use 4 spaces for indentation.
- Use snake_case for functions and variables.
- Ensure all headers have proper include guards.
