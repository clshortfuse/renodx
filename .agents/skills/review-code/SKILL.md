---
name: review-code
description: "Evidence-based RenoDX code review and final implementation review. Use when reviewing code, auditing a utility or file, checking dead or unused code, unreachable branches, ineffective settings, C++ style, DRY, readability, single-use helpers, silent returns, assertions, failure handling, ownership, thread safety, cross-addon state, or validating a cleanup before reporting completion."
argument-hint: "Files or change scope to review"
---

# Review code

The C++ authoring/style policy and P0 evidence gate apply only outside
`src/games/**`. Use game guidance and domain review for game-local changes;
do not require the C++ helper inventory or style completion gate for them.

## Boundary

This skill owns source inspection and evidence collection, including the final
review of implementation work. It does not authorize edits for a review-only
request. Coding policy and the completion gate live in
[`docs/CXX_STYLE.md`](../../../docs/CXX_STYLE.md); do not maintain a second copy here.

For PR/domain review, also apply the
[RenoDX domain review skill](../../../.github/skills/code-review/SKILL.md).
For graphics behavioral proof, hand off to
[graphics-runtime-testing](../graphics-runtime-testing/SKILL.md).
Do not require HDR-specific analysis for unrelated utilities. For other languages,
use their applicable repository rules and mark C++-specific requirements N/A.

## Procedure

1. **Establish scope before inspecting.** Read root and applicable nested `AGENTS.md` files explicitly (do not assume nested files were auto-loaded) and the full C++ guide when relevant. List requested files/regions and separate
   review-only work from authorized fixes. Inspect Git status, including untracked
   files: an empty diff does not mean a new file has no code to review. Do not
   delete scratch files or modify unrelated work to make a review look clean.
2. **Open a review record.** Reuse the task's repository Markdown plan or start
   one in its established documentation/development area using the
   [record template](templates/review-record.md). Set checks to `Not reviewed`
   initially. Record scope exclusions explicitly, not after reporting success.
3. **Read the source and contracts.** Read all requested implementation, not only
   search hits. Follow callers, initialization, cleanup, and relevant neighboring
   utilities. Search for definitions and usages; use language-aware references
   when available. Record search limitations such as generated or external callers.
   For staged reviews, inspect the index content rather than substituting working-tree
   files; record the base revision and full staged blob IDs. Maintain a coverage
   ledger of inspected files/regions and remaining scope. Earlier review reports
   and inventories are navigation aids, not evidence that this review read the
   current source. A targeted recheck must be labeled as such, not a full review.
4. **Populate the helper inventory.** Include short functions, forwarding methods,
   lambdas, templates, and indirect entry points. Resolve actual callers and
   their enclosing functions. First classify public API boundaries using the
   guide's public-API preservation rule; do not infer private helper status or
   recommend folding from workspace caller counts. Apply reuse rules only to
   private implementation helpers. Apply the guide's exemptions to each
   entry. Do not infer compliance from a meaningful name or apparent complexity.
   **Audit dead and ineffective code** across the requested scope and connected
   paths: functions, branches, flags, settings, state, callbacks, registrations,
   computed values, and associated cleanup. Trace initial values, every writer,
   reachable configurations and entry points, and every reader to observable
   effects; a call that only writes a default value does not prove a feature is
   reachable. Distinguish inactive or test-only paths from supported optional
   paths and external APIs. Search the reviewed snapshot, including the index
   for staged reviews, and inspect indirect calls, registrations, shared state,
   and relevant untracked source when applicable. Record evidence, coverage,
   and disposition in the dead-code audit; searches alone do not prove absence.
   Preserve public APIs and shared contracts unless an explicit migration is
   requested; report uncertain external use rather than claiming it is dead.
   For a proven private dead feature, identify its complete related state,
   registration, teardown, and ABI implications in an actionable finding.
5. **Populate the failure-path audit.** Search for returns, catches, assertions,
   throw/terminate paths, and status-returning operations; inspect their surrounding
   control flow and callers. Record classifications and Release behavior required
   by the gate. Search is a navigation aid, not proof of exhaustive coverage.
   For each existing, added, or proposed guard, cite the concrete caller, backend,
   and condition that can occur under valid use. A runtime observation, source
   trace, or documented contract tied to that path counts; a possible error
   return or a trace that starts *after* an assumed failure does not. Without
   that evidence, record the hypothetical failure as an open question, not a
   defect or commit blocker. **An unjustified guard in the code is itself a
   review finding.** Apply this to retained code as well as new edits. If the
   inspected caller and backend contracts exclude the guarded condition or
   provide no realistic basis for it, flag the guard for removal, or replace it
   with an assertion at the origin if it checks a programmer invariant. If
   coverage is incomplete, mark the guard unassessed rather than assuming it
   is either necessary or safe to remove.
   Then show what the guard changes for the caller. Flag guards that repeat an
   invariant or an earlier check, merely forward the same failure, or add hot-path
   work without a distinct response. Prefer the earliest owning boundary and the
   smallest sufficient response; use assertions for established programmer
   invariants, not as a substitute for handling real operational errors in Release.
6. **Review structure and remaining policy.** Trace each behavior and ownership
   transition to its authoritative implementation. Inspect repeated policies,
   forwarding layers, needless indirection, locking/lifetime, and all remaining
   guide sections. Verify current `docs/CXX_STYLE.md` rules directly (including
   avoiding computing values before guarding conditionals unless justified on a
   hot path) rather than relying on prior summaries. Compare existing utility
   patterns without assuming existing code is compliant. Record evidence and
   concrete findings.
   Explicitly audit the production/test boundary: test-only macros, environment
   overrides, forced outcomes, debug/probe state, enum members, and diagnostic
   strings. Inspect declarations and consumers outside compile guards too. Record
   each candidate's production purpose or required removal; tests needing a hook
   do not establish a production purpose. Keyword scans supplement source reading
   and cannot establish that no test scaffolding remains.
7. **Act within scope.** For review-only work, deliver actionable findings. For
   authorized fixes, correct findings without creating prohibited abstractions;
   then re-read changed code and update affected caller/failure inventories.
   New edits invalidate prior evidence for those paths until rechecked.
8. **Validate separately.** Run relevant diagnostics and the smallest applicable
   tests/builds. Record exactly what they establish and what remains untested.
   Do not equate compile success, formatting, or passing tests with policy compliance.
9. **Apply the completion gate.** Check the final source against the record and
   follow the guide's completion rules. Report findings first, then validation
   and limitations. Link the record. Include `RenoDX review checklist` in a formal
   review; surface any `Not reviewed` items as incomplete review, never as Pass.
   Before any whole-change approval or "commit-ready" verdict, reconcile the
   coverage ledger with the entire requested scope and verify snapshot identity
   again. Missing coverage blocks that verdict, even if all tests pass. Report
   source-review coverage and runtime validation separately; neither substitutes
   for the other. For PRs touching `src/games/**`, apply the domain checklist
   and **Blocking shader reviewability gate** in
   `.github/instructions/renodx-code-review.instructions.md` /
   `.github/skills/code-review/SKILL.md` (the game-local exemption from the core
   C++ structural gate does not exempt game shaders from reviewability).

## Evidence quality checks

- A helper row needs locations for real callers, not merely a numeric count.
- A callback exemption needs the registration or API contract, not just a name
  beginning with `On`.
- A dead-code finding needs reachable entry-point, write/read, and consumer
   evidence; a lack of repository callers does not prove a public API is unused.
- A silent-return classification needs the reachable condition and caller
  response; an optional parameter's documented sentinel is not an invariant error.
- A DRY finding must identify duplicated behavior/policy, not merely matching text.
- A clean review must reflect the complete requested scope and final source.
  If tools or time prevent inspection, preserve `Not reviewed` and say so.

These instructions organize an auditable review; they do not mechanically block
an agent from skipping it. Do not claim automated enforcement or invent evidence.