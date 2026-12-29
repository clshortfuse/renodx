# Code review record: <task>

## Scope

- Request and review-only versus authorized-fix mode:
- Files/regions requested:
- Files/regions inspected (including untracked files):
- Applicable instructions:
- Exclusions and unresolved scope:
- Final-source revision or working-tree checkpoint:

## Source coverage ledger

For staged reviews, record the base revision and full index blob IDs. Read index
content, not a potentially different working tree. Prior reports are navigation
aids, not current coverage evidence. Leave unread regions explicitly Not reviewed.

| File and snapshot identity | Requested regions | Regions read this review | Remaining scope/status |
|---|---|---|---|

## Production/test-boundary audit

Inspect test macros, environment overrides, forced outcomes, debug/probe state,
enum values, diagnostic strings, and their consumers, including outside guards.
Searches alone do not prove absence; record source coverage even when no candidates
are found.

| Location/candidate or inspected region | Production purpose and consumer evidence | Finding/disposition |
|---|---|---|

## Helper and entry-point inventory

| Definition location | Actual call-site locations and enclosing functions | Indirect/API contract evidence | Disposition under guide |
|---|---|---|---|

## Failure-path audit

Include normal early returns as well as suspicious paths. Group equivalent paths
only when every covered location is listed.

| Location/condition | Classification | Caller/contract evidence | Handling and Release behavior | Finding/disposition |
|---|---|---|---|---|

## Dead and ineffective code audit

Trace definitions, reachable entry points, initial values and writes, reads,
observable effects, registrations and cleanup. Distinguish private dead code,
test-only or inactive paths, supported optional paths, and public/shared contracts.
Record search scope and unresolved external consumers; do not infer that a public
API is dead from missing repository callers. Include staged versus working-tree
evidence where relevant.

| Location/candidate or inspected region | Writers and reachable entry points | Readers and observable effects | API/ABI boundary and disposition |
|---|---|---|---|

## DRY and readability candidates

| Locations | Behavior/ownership/indirection being checked | Authoritative implementation or justification | Finding/disposition |
|---|---|---|---|

## RenoDX review checklist

Use Pass, Needs comment, Not reviewed, or N/A. N/A requires a reason.

| Check | Status | Evidence or reason |
|---|---|---|
| Requested scope and final-source coverage | Not reviewed | |
| Production/test boundary, including declarations outside guards | Not reviewed | |
| Helper reuse and entry-point exceptions | Not reviewed | |
| Dead and ineffective code and reachable configurations | Not reviewed | |
| Failure policy and Release behavior | Not reviewed | |
| DRY and local readability | Not reviewed | |
| Formatting, naming/linkage, initialization, file boundaries | Not reviewed | |
| Parameters, ownership, and lifecycle | Not reviewed | |
| Concurrency and cross-addon contracts | Not reviewed | |
| API compatibility and change scope | Not reviewed | |
| Applicable domain checklist | Not reviewed | |

## Findings

For each finding: location, rule, evidence/consequence, actionable correction,
and status. Keep unresolved findings visible after fixes.

## Validation (not style evidence)

| Command/check | Observed result | What it establishes and limits |
|---|---|---|

## Final-source recheck

- Snapshot identity reverified against reviewed source:
- Coverage ledger reconciled with the full requested scope:
- Changed paths and inventory entries reinspected:
- Unresolved mandatory findings:
- Not-reviewed items and blockers:
- Conclusion (compliant in stated scope / findings remain / review incomplete):

Do not give whole-change approval or a commit-ready verdict with unread requested
scope. Label targeted rechecks explicitly. Passing tests cannot clear source-review
or production-hygiene gaps.