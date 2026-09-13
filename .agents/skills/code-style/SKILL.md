---
id: code-style-1
name: code-style
description: >
  Learns the coding conventions of the AsasNetKernel codebase by combining
  two sources of truth: (1) a structured rules summary extracted from
  approved source files, and (2) a small set of verbatim "golden example"
  snippets the agent imitates directly. Golden examples take priority over
  the written rules whenever the two disagree, since real code is a more
  reliable style signal for an LLM than an abstract description. The skill
  is strictly read-only on source code; it only writes to its own cache
  file and only reads from code that has already passed the full
  Writer to Tester to Reviewer to Manager to user approval pipeline.
category: style
risk: none

used_by:
  - writer-memory-001
  - reviewer-memory-001

learning_method:
  primary: golden_examples
  secondary: extracted_rules
  rationale: >
    Agents reproduce style more accurately from real reference snippets
    than from prose descriptions. Extracted rules exist only as a quick
    lookup summary and a tie-breaker when a golden example does not
    cover a specific case.

source_eligibility:
  only_learn_from: approved_code
  approved_code_definition: >
    Code that has completed the full pipeline and received final
    user approval. Code still under review, rejected code, or
    work-in-progress files must never be used as a style source.

cache:
  file: .agent-style-code.md
  location: same directory as the module being analyzed
  version_field: true
  last_updated_field: true
  behavior:
    first_run: >
      Scan the approved source files of the relevant module, extract the
      rules checklist below, select golden examples, and write both into
      the cache file with a version number and timestamp.
    subsequent_runs: >
      Read the cache file directly. Do not rescan the codebase.
    refresh_triggers:
      - cache file is missing
      - user or manager explicitly requests a refresh
      - a newly approved file changes an existing pattern significantly
    incremental_update: >
      When a new file is approved through the full pipeline, update the
      cache by adding or replacing relevant golden examples and rule
      entries instead of rescanning the entire module from scratch.

scaling_strategy:
  small_module: full_scan
  large_module: >
    If the module grows too large to scan in full, restrict analysis to
    the specific submodule relevant to the current task, plus any files
    explicitly pinned as golden examples, instead of scanning the entire
    tree on every run.

conflict_resolution:
  rule: most_recently_approved_wins
  detail: >
    If two approved files show different conventions for the same case,
    the more recently approved one is treated as canonical, since it
    reflects the latest accepted standard, not necessarily the older one.

golden_examples:
  selection_criteria:
    - fully approved through the complete pipeline
    - representative of a common pattern, not an edge case
    - short enough to serve as a direct in-context reference
  candidates:
    - include/Memory/Model/pool_template.h
    - src/Memory/Model/Fast/Core/conn_pool.c
    - src/Memory/Model/Fast/Core/net_buf.c
  max_snippet_lines: 40

rules_checklist:
  naming:
    - variable_case_style
    - function_prefix_convention
    - constant_and_macro_case_style
    - struct_and_typedef_naming

  formatting:
    - brace_style
    - indentation_style_and_width
    - pointer_symbol_placement
    - max_line_length

  in_code_documentation:
    - comment_style_line_or_block
    - function_header_format
    - comment_language

  error_handling:
    - kerror_usage_pattern
    - return_value_check_pattern

  file_structure:
    - include_order
    - header_guard_style
    - function_ordering_public_before_private

  design_philosophy:
    - prefer_custom_implementation_over_heavy_dependency
    - link_to_skill: low-level-minimal-deps

output_format:
  cache_file_must_contain:
    - version_and_last_updated_header
    - rules_checklist_with_extracted_values
    - golden_example_snippets_verbatim
    - one_line_justification_per_rule_pointing_to_its_source_file

restrictions:
  - never_modify_source_code
  - never_learn_from_unapproved_or_rejected_code
  - never_invent_a_convention_not_observed_in_approved_code
---