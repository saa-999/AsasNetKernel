# AsasNetKernel

Low-level network kernel written in C.

- Public headers: `include/asas/` · sources and private headers: `src/` · vendored code: `third_party/` · examples: `examples/` · docs: `docs/` · tests: `tests/`
- Build: `make` (outputs `build/libasas.a` and the example binary `build/Alpha`; the epoll backend runs on wepoll for Windows targets). Clean: `make clean`.

## Working rules

- **Any change to the Memory subsystem (`include/asas/mm/`, `src/mm/`) must go through the `memory-pipeline` skill**: manager → writer → tester → reviewer → manager → user approval → docs. Run it automatically; don't make the user call each agent.
- All kernel C code follows the `code-style` and `low-level-minimal-deps` skills.
- Memory-safety audits use `check-overflow` (report: `docs/reports/asas-overflow.md`); fixes for its findings use `fix-overflow`.

## Layout of the Claude setup

- `.claude/agents/`: memory-manager, memory-writer, memory-tester, memory-reviewer, memory-md-writer
- `.claude/skills/`: memory-pipeline, check-overflow, fix-overflow, code-style, low-level-minimal-deps
- `.agents/`: the original definitions for the previous tool, kept as the source these were converted from.
