---
id: low-level-minimal-deps-1
name: low-level-minimal-deps
description: >
  Encodes the engineering philosophy of AsasNetKernel: write code that is
  mathematically simple, data-structure driven, and mechanically sympathetic
  to the underlying CPU and memory system, rather than relying on heavy
  external libraries or general-purpose abstractions. A custom, purpose-built
  implementation is preferred whenever it can be simpler, faster, or more
  predictable than a generic library equivalent for this kernel's specific
  access patterns. This skill guides how code should be structured and
  optimized; it does not replace correctness review or testing.
category: engineering-philosophy
risk: none

used_by:
  - writer-memory-001
  - reviewer-memory-001

core_principle:
  name: mechanical_sympathy
  statement: >
    Code should be written with an understanding of how the CPU, cache
    hierarchy, and memory bus actually behave, not just what is
    algorithmically correct on paper. The majority of real performance
    gains come from a clean, predictable data layout and access pattern,
    not from clever instruction-level tricks. Micro-optimizations are the
    last step, not the first.

dependency_policy:
  default: prefer_custom_implementation
  allow_external_dependency_only_if:
    - the standard or third-party function is proven correct and stable
    - a custom version would not meaningfully improve speed, size, or control
    - the dependency is small, auditable, and has no hidden allocations
  require_written_justification: true
  justification_must_state:
    - what the dependency does
    - why a custom implementation is worse in this specific case
    - size and behavior impact on the kernel

data_layout_rules:
  prefer_contiguous_over_pointer_chasing: true
  rationale: >
    Linked, pointer-based structures cause cache misses on every traversal
    step. Flat, contiguous pools and arrays keep related data close together
    and allow the CPU prefetcher to work effectively.
  struct_of_arrays_when:
    - a hot loop touches only a subset of fields across many elements
    - different fields have different access frequencies
  array_of_structs_when:
    - all fields of an element are typically accessed together
  cache_line_awareness:
    - group frequently accessed (hot) fields together at the start of a struct
    - separate rarely accessed (cold) fields into a different structure or tail
    - align shared, concurrently written fields to their own cache line to
      prevent false sharing between threads
  sizing_rule:
    - size pools, buffers, and ring structures as powers of two
    - use bitmask indexing (index & (size - 1)) instead of modulo division
      whenever the size is a power of two

algorithmic_rules:
  prefer_closed_form_over_iteration: >
    When a direct mathematical or bitwise formula exists for a computation
    (for example, rounding up to the next power of two, or computing a
    bit count), prefer it over an equivalent loop.
  bitmask_over_multiple_booleans: >
    Represent multiple related boolean states as bits in a single integer
    flag field instead of separate boolean fields, when they are checked
    or set together.
  avoid_division_when_avoidable: >
    Replace division and modulo by non-power-of-two constants with
    multiplication, shifts, or precomputed reciprocal constants where the
    divisor is fixed and known at compile time.
  branchless_only_where_justified:
    apply_when:
      - the branch is in a proven hot path
      - the branch is data-dependent and unpredictable to the CPU
      - a benchmark shows a measurable improvement
    do_not_apply_when:
      - the branch is rare or predictable
      - it would meaningfully reduce code clarity without a measured benefit
    required_evidence: benchmark_result_from_tester

memory_management_rules:
  allocation_strategy: arena_or_pool_first
  rationale: >
    Bump-pointer allocation from a preallocated region and bulk
    deallocation of an entire region are both faster and more predictable
    than repeated general-purpose allocation and individual freeing.
  rules:
    - no allocation inside per-packet or per-request hot paths; allocate
      pools once at initialization or configuration time
    - every allocation function must accept or document its alignment
      requirement explicitly, never rely on an implicit default
    - prefer resetting a pool's offset to zero over freeing elements
      individually when the whole region shares one lifetime
    - track fragmentation risk explicitly for any pool that supports
      individual frees, and document the mitigation strategy used

concurrency_rules:
  single_writer_principle: >
    Prefer designs where a single thread owns write access to a given
    memory region, minimizing contention and the need for synchronization.
  shared_structures:
    - use lock-free, atomic-operation-based designs for structures shared
      between producer and consumer threads (for example connection or
      buffer queues)
    - size such structures as powers of two so index wraparound uses a
      bitmask instead of modulo
    - pad or align independently-written control variables (such as head
      and tail indices) onto separate cache lines to avoid false sharing
    - never introduce a lock where a lock-free or single-writer design is
      achievable without a measured correctness or complexity cost

correctness_boundary:
  rule: performance_never_excuses_undefined_behavior
  detail: >
    No optimization technique in this skill may rely on unspecified or
    undefined behavior across the platforms declared in asas_platform.h.
    Any bit-level or arithmetic trick must be verifiable as portable and
    correct, not merely fast on one compiler or architecture.

premature_optimization_guard:
  rule: >
    Any non-obvious optimization (branchless rewrite, bit trick, custom
    layout) must be accompanied by a short note explaining the expected
    benefit and how it will be verified. Optimizations without a stated
    reason or verification path should default to the simplest correct
    implementation instead.
reference_anchors:
  selection_criteria:
    - fully approved through the complete pipeline
    - clearly demonstrates at least one rule from this skill
      (arena allocation, cache-line grouping, power-of-two sizing,
      lock-free design, branchless rewrite with justification, etc.)
    - representative of a common, reusable pattern, not a one-off edge case

  seed_files:
    note: >
      These are the current starting anchors because they are the only
      files that exist so far. They are not permanent and will be
      superseded or joined by better examples as the kernel grows.
    files:
      - include/Memory/Model/pool_template.h
      - src/Memory/Model/Fast/Core/conn_pool.c
      - src/Memory/Model/Fast/Core/net_buf.c

  update_policy:
    trigger: on_new_file_final_approval
    action: evaluate_new_file_against_selection_criteria
    if_match_and_pattern_not_yet_represented: add_as_new_anchor
    if_match_and_better_than_existing_anchor: replace_older_anchor
    max_anchors_per_pattern: 2

  pruning:
    trigger: manual_review_only
    action: >
      Remove an anchor if it becomes outdated, gets rewritten, or no
      longer reflects the kernel's current best practice for that pattern.
      
interaction_with_reviewer:
  requirement: >
    The Reviewer must verify that any dependency usage, allocation
    pattern, or branchless rewrite in submitted code includes its
    required justification or benchmark evidence as defined above.
    Missing justification is treated as a review failure, independent
    of whether the code is otherwise correct.
---