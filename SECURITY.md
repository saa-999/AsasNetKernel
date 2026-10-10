# Security Policy

## Reporting a Vulnerability

If you discover a security vulnerability in AsasNetKernel, **do not open a public issue.** Instead, report it privately:

- Email the maintainer directly with a description of the vulnerability, steps to reproduce, and the affected files or functions.

We will acknowledge receipt within 72 hours and aim to provide an initial assessment within one week.

## Vulnerability Handling Process

AsasNetKernel uses a structured security audit workflow:

1. **Detection** — The `check-overflow` skill performs read-only penetration testing of the memory subsystem and related code, producing a detailed findings report.
2. **Remediation** — The `fix-overflow` skill patches confirmed vulnerabilities based on the detection report.
3. **Verification** — Fixes are re-audited to confirm the vulnerability class has been addressed.

The current audit report is available at [`docs/reports/overflow-audit-2026-09-10.md`](docs/reports/overflow-audit-2026-09-10.md).

## Current Status

The most recent audit (2026-09-09) assessed 7 memory-safety findings across the allocator and pool subsystems:

| Status | Count | Details |
|---|---|---|
| Patched | 6 | Integer overflow in `ASAS_TOTAL_SIZE`, addition overflow in `asas_arena_create`, TOCTOU in error globals, integer overflow in arena allocation, use-after-free in arena control, missing `asas_last_os_error` definition |
| Partially Resolved | 1 | Double-free heuristic in pool return functions (Finding 5) — a runtime guard (`available_count >= capacity`) has been added, but the mitigation is heuristic rather than definitive |

## Supported Versions

AsasNetKernel is under active development and has not reached a stable release. Security fixes are applied to the latest development branch only.
