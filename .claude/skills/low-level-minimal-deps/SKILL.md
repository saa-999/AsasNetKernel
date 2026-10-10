---
name: low-level-minimal-deps
description: AsasNetKernel's engineering philosophy — mechanical sympathy, minimal dependencies, cache-friendly data layout, arena/pool allocation, lock-free single-writer concurrency, and justified optimizations. Use when designing, writing or reviewing kernel C code, especially in hot paths, allocators, buffers and queues. Guides structure and optimization; it does not replace correctness review or testing.
---

# Low-level, minimal-dependency engineering

Write code that is mathematically simple, driven by data structures, and sympathetic to how the CPU and memory system actually work, instead of leaning on heavy external libraries or general-purpose abstractions. Prefer a custom, purpose-built implementation whenever it can be simpler, faster or more predictable than a generic library for this kernel's specific access patterns.

## Core principle: mechanical sympathy

Write with an understanding of how the CPU, cache hierarchy and memory bus behave, not only what is algorithmically correct on paper. Most real performance gains come from a clean, predictable data layout and access pattern, not from clever instruction-level tricks. **Micro-optimizations are the last step, not the first.**

## Dependency policy

Default: **prefer a custom implementation.** Allow an external (standard or third-party) dependency only if all of these hold:
- it is proven correct and stable;
- a custom version would not meaningfully improve speed, size or control;
- it is small, auditable, and has no hidden allocations.

Every dependency needs a **written justification** stating what it does, why a custom implementation is worse in this specific case, and its size and behavior impact on the kernel.

## Data layout

- **Prefer contiguous memory over pointer chasing.** Linked, pointer-based structures cause a cache miss at every traversal step. Flat pools and arrays keep related data together and let the prefetcher work.
- **Struct of arrays** when a hot loop touches only some fields across many elements, or fields have different access frequencies.
- **Array of structs** when all fields of an element are usually accessed together.
- **Cache-line awareness:**
  - group hot fields together at the start of a struct;
  - move rarely used (cold) fields into a separate structure or the tail;
  - put shared, concurrently written fields on their own cache line to prevent false sharing.
- **Sizing:** size pools, buffers and rings as powers of two, and index with `index & (size - 1)` instead of `%`.

## Algorithms

- **Closed form over iteration:** when a direct mathematical or bitwise formula exists (rounding up to the next power of two, bit counting), prefer it over a loop.
- **One bitmask over several booleans:** when related flags are checked or set together, store them as bits of a single integer.
- **Avoid division:** replace division or modulo by a fixed, compile-time-known non-power-of-two divisor with multiplication, shifts or a precomputed reciprocal.
- **Branchless code only when justified:**
  - apply when the branch is in a proven hot path, is data-dependent and unpredictable, **and** a benchmark shows a measurable gain;
  - do not apply when the branch is rare or predictable, or when it hurts clarity without a measured benefit;
  - required evidence: a benchmark result from the Tester.

## Memory management

Strategy: **arena or pool first.** Bump-pointer allocation from a preallocated region and bulk release of the whole region are faster and more predictable than repeated general-purpose allocation and individual frees.

- No allocation inside per-packet or per-request hot paths; allocate pools once at initialization or configuration time.
- Every allocation function must accept or document its alignment requirement explicitly; never rely on an implicit default.
- When a whole region shares one lifetime, reset the pool's offset to zero instead of freeing elements one by one.
- For any pool that supports individual frees, track the fragmentation risk explicitly and document the mitigation.

## Concurrency

- **Single-writer principle:** prefer designs where one thread owns write access to a memory region, minimizing contention and synchronization.
- For structures shared between producer and consumer threads (connection or buffer queues):
  - use lock-free, atomic-operation-based designs;
  - size them as powers of two so index wraparound uses a bitmask;
  - put independently written control variables (head and tail indices) on separate cache lines;
  - never introduce a lock where a lock-free or single-writer design is achievable without a measured correctness or complexity cost.

## Correctness boundary

**Performance never excuses undefined behavior.** No technique here may rely on unspecified or undefined behavior on any platform declared in `include/asas/platform.h`. Every bit-level or arithmetic trick must be verifiably portable and correct, not merely fast on one compiler or architecture.

## Guard against premature optimization

Any non-obvious optimization (branchless rewrite, bit trick, custom layout) must come with a short note on the expected benefit and how it will be verified. Without a stated reason and a verification path, use the simplest correct implementation.

## Reference anchors

Files that exemplify these rules. Selection criteria: fully approved through the pipeline; clearly demonstrates at least one rule here (arena allocation, cache-line grouping, power-of-two sizing, lock-free design, justified branchless rewrite…); represents a common, reusable pattern rather than a one-off.

Current seed anchors (the only approved files so far; they will be joined or replaced as the kernel grows):
- `src/mm/pool_template.h`
- `src/mm/conn_pool.c`
- `src/mm/net_buf.c`

Updating: when a new file gets final approval, evaluate it against the criteria. If it matches a pattern not yet represented, add it; if it is better than an existing anchor for its pattern, replace that anchor. **At most 2 anchors per pattern.** Remove an anchor only in a manual review, when it is outdated, rewritten, or no longer reflects current best practice.

## For the Reviewer

Verify that every dependency, allocation pattern and branchless rewrite in submitted code carries its required justification or benchmark evidence as defined above. **Missing justification is a review failure**, even if the code is otherwise correct.
