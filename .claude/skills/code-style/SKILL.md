---
name: code-style
description: Coding conventions of AsasNetKernel (naming, formatting, comments, error handling, file structure), learned from approved source files and golden examples. Use before writing or modifying any C code in the kernel, and when reviewing code for style consistency.
---

# AsasNetKernel code style

Learn the kernel's conventions from two sources:

1. **Golden examples (primary).** Short, verbatim snippets from approved files that you imitate directly.
2. **Extracted rules (secondary).** A summary checklist, used for quick lookup and as a tie-breaker when no golden example covers the case.

When the two disagree, **the golden examples win**: real code is a more reliable style signal than a prose description.

This skill is **read-only on source code**. The only file it writes is its own cache.

## Which code you may learn from

Learn only from **approved code**: code that has passed the whole pipeline (Writer → Tester → Reviewer → Manager → user approval). Never use code that is still under review, was rejected, or is work in progress as a style source.

## The cache file

- **File:** `.agent-style-code.md`, in the same directory as the module being analyzed (e.g. `src/mm/.agent-style-code.md`).
- **First run** (cache missing): scan the module's approved source files, fill in the checklist below, select golden examples, and write both to the cache with a version number and a last-updated date.
- **Later runs:** read the cache directly. Do not rescan the codebase.
- **Refresh** when: the cache file is missing; the user (or Memory-Manager) explicitly asks for a refresh; or a newly approved file significantly changes an existing pattern.
- **Incremental update:** when a new file is approved, add or replace the relevant golden examples and rule entries. Do not rescan the whole module.

### What the cache must contain

- A header with the version and last-updated date.
- The rules checklist below, filled in with the values you extracted.
- The golden example snippets, verbatim.
- One line per rule naming the source file it came from.

## Golden examples

Selection criteria:
- fully approved through the complete pipeline
- representative of a common pattern, not an edge case
- short enough to serve as a direct reference (**40 lines max** per snippet)

Current candidates:
- `src/mm/pool_template.h`
- `src/mm/conn_pool.c`
- `src/mm/net_buf.c`

## Rules checklist (extract a value for each item)

**Naming:** variable case style · function prefix convention · constant and macro case style · struct and typedef naming

**Formatting:** brace style · indentation style and width · pointer `*` placement · max line length

**In-code documentation:** line vs block comments · function header format · comment language

**Error handling:** `kerror` usage pattern · return-value check pattern

**File structure:** include order · header guard style · public functions before private ones

**Design philosophy:** prefer a custom implementation over a heavy dependency (see the `low-level-minimal-deps` skill).

## Scaling

- **Small module:** scan it fully.
- **Large module:** analyze only the submodule relevant to the current task, plus the files pinned as golden examples, instead of the whole tree every time.

## Conflicts

If two approved files show different conventions for the same case, **the most recently approved one wins**, since it reflects the latest accepted standard.

## Restrictions

- Never modify source code.
- Never learn from unapproved or rejected code.
- Never invent a convention that is not observed in approved code.
