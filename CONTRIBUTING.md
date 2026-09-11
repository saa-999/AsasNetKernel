# Contributing to AsasNetKernel

Thank you for considering contributing to AsasNetKernel.

## Development Setup

1. Install requirements: `gcc` (or `clang`), `make`, and `libssl-dev` (OpenSSL development headers).
2. Clone the repository.
3. Build the project using the scripts in `scripts/` (see the [Install section](README.md#install) for current build status).
4. Run tests: `cd tests && make test`.

> **Note:** The root build system is under construction — there is no root `Makefile` yet. See the [README](README.md#install) for details on current limitations.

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
