# Contributing to Asas Server

First off, thank you for considering contributing to Asas Server!

## Development Setup
1. Install requirements: `gcc`, `cmake`, `make`.
2. Clone the repository.
3. Build the project: `make`.
4. Run tests: `make test`.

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
2. Update `CHANGELOG.md` if applicable.
3. Update documentation if you've changed the API or architecture.
4. Submit the PR with a clear description of changes.

## Code Style
- Follow the existing C style in the project.
- Use 4 spaces for indentation.
- Use snake_case for functions and variables.
- Ensure all headers have proper guards.
