---
id: multi-agent-workflow-memory
name: Memory Subsystem Multi-Agent Workflow
description: >
  Defines the full execution pipeline for the Memory subsystem team of
  AsasNetKernel: Memory-Manager, Memory-Writer, Memory-Tester,
  Memory-Reviewer, and Memory-MD-Writer. The orchestrator must follow
  this pipeline automatically whenever a user request targets the
  Memory module, without requiring the user to address each agent
  individually.
category: orchestration
module: Memory

agents:
  manager: manager-memory-001
  writer: writer-memory-001
  tester: tester-memory-001
  reviewer: reviewer-memory-001
  md_writer: md-writer-memory-001

entry_point:
  trigger: user_request_targeting_memory_module
  first_action: manager-memory-001.issue_command_to(writer-memory-001)

pipeline:
  - step: 1
    agent: writer-memory-001
    action: write_or_modify_code
    input_from: manager-memory-001
    output_to: tester-memory-001

  - step: 2
    agent: tester-memory-001
    action: compile_and_run_safety_checks
    input_from: writer-memory-001
    on_pass:
      output_to: reviewer-memory-001
    on_fail:
      output_to: writer-memory-001
      requires: failed_test_name, execution_log_excerpt, reproduction_steps
      resume_at_step: 1

  - step: 3
    agent: reviewer-memory-001
    action: review_code_logic_and_security
    input_from: tester-memory-001
    on_approve:
      output_to: manager-memory-001
      payload: detailed_review_report
    on_reject:
      output_to: writer-memory-001
      requires: rejection_details_with_category
      resume_at_step: 1

  - step: 4
    agent: manager-memory-001
    action: evaluate_review_report
    input_from: reviewer-memory-001
    on_approve:
      output_to: user
      payload: summary_for_user_decision
    on_reject:
      output_to: writer-memory-001
      requires: rejection_reason
      resume_at_step: 1

  - step: 5
    agent: user
    action: final_decision
    input_from: manager-memory-001
    on_approve:
      output_to: md-writer-memory-001
      action: finalize_and_document
    on_reject:
      output_to: writer-memory-001
      requires: user_feedback
      resume_at_step: 1

  - step: 6
    agent: md-writer-memory-001
    action: generate_or_update_documentation
    input_from: user_approval
    scope: docs/Memory/
    triggers_reference_anchor_update: true

failure_routing:
  rule: feedback_always_returns_to_writer_directly
  exception: none

constraints:
  - manager-memory-001 never receives raw source code, only reports
  - md-writer-memory-001 only activates after final user approval
  - any rejection at any step restarts the pipeline from step 1
  - orchestrator must not require the user to invoke each agent manually
---

## Flow Summary

1. User issues a request targeting the Memory module.
2. Memory-Manager instructs Memory-Writer.
3. Memory-Writer produces or modifies code and hands it to Memory-Tester.
4. Memory-Tester compiles and runs safety checks.
   - Pass: forwards to Memory-Reviewer.
   - Fail: sends detailed failure feedback directly to Memory-Writer.
5. Memory-Reviewer reviews logic and security.
   - Approve: sends a detailed report to Memory-Manager.
   - Reject: sends detailed feedback directly to Memory-Writer.
6. Memory-Manager evaluates the report.
   - Approve: presents a summary to the user.
   - Reject: sends feedback to Memory-Writer.
7. User makes the final call.
   - Approve: Memory-MD-Writer documents the change.
   - Reject: feedback goes to Memory-Writer.
8. Any rejection at any point restarts the cycle from Memory-Writer.