---
name: memory-pipeline
description: Runs the multi-agent pipeline (manager → writer → tester → reviewer → manager → user → docs) for any change to the AsasNetKernel Memory subsystem (include/asas/mm/, src/mm/). Use automatically whenever a request would write or modify code in the Memory module, without making the user call each agent.
---

# Memory subsystem pipeline

You (the main session) are the **orchestrator**. Subagents cannot call each other, so you launch each one with the Agent tool, pass it the previous step's output **in full**, and route its result. The user should never have to invoke an agent manually.

Agents: `memory-manager`, `memory-writer`, `memory-tester`, `memory-reviewer`, `memory-md-writer`.

Every agent starts without this conversation's context, so each prompt must include: the user's original request, the current brief, and every report or feedback item the step depends on.

## Steps

**0. Brief.** Launch `memory-manager` in *Mode A* with the user's request. Its brief is the Writer's input.

**1. Write.** Launch `memory-writer` with the brief (and, on a retry, all accumulated feedback). Output → Tester.

**2. Test.** Launch `memory-tester` with the Writer's handoff.
- `RESULT: PASS` → step 3.
- `RESULT: FAIL` → back to step 1 with the failed test name, log excerpt and reproduction steps.

**3. Review.** Launch `memory-reviewer` with the Writer's handoff and the Tester's report.
- `DECISION: APPROVE` → step 4 with the detailed report.
- `DECISION: REJECT` → back to step 1 with the rejection details (each with its category).

**4. Manager evaluation.** Launch `memory-manager` in *Mode B* with the Reviewer's report and the Tester's result.
- `DECISION: APPROVE` → step 5 with the summary.
- `DECISION: REJECT` → back to step 1 with the reason.

**5. User decision.** Present the Manager's summary to the user and ask them to approve or reject (use AskUserQuestion when available).
- Approve → step 6.
- Reject → back to step 1 with the user's feedback.

**6. Document.** Launch `memory-md-writer` with the approved change. It writes under `docs/mm/`. Then update reference anchors / golden examples in the `code-style` cache (`.agent-style-code.md`) and the `low-level-minimal-deps` anchor list if it reports that the new files qualify.

## Rules

- **Feedback always goes straight back to memory-writer**, from any step. No exceptions.
- **Any rejection restarts from step 1.** Keep a running list of all feedback so earlier points are not lost on later rounds.
- memory-manager never receives raw source code, only reports.
- memory-md-writer runs **only** after the user's final approval.
- **Loop guard:** if the same change is rejected 3 times in a row, stop and show the user the outstanding feedback and ask how to proceed, instead of looping forever.
- Between steps, tell the user in one short line which step is running and its result (e.g. "Tester: PASS → review").

## Flow summary

```
user request
   └─► Manager (brief) ─► Writer ─► Tester ──PASS──► Reviewer ──APPROVE──► Manager ──APPROVE──► User ──APPROVE──► MD-Writer
                            ▲          │FAIL            │REJECT              │REJECT             │REJECT
                            └──────────┴────────────────┴────────────────────┴───────────────────┘
```
