# RenoDX C++ style guide

Scope: applies to RenoDX-authored C++ under `src/` **outside `src/games/**`**.
Game-local code uses `src/games/AGENTS.md` and domain/scaffold review. Vendored
code under `external/` follows its upstream project. Apply to new code and
touched regions; existing code does not need rewriting solely to match this guide.

## Required pre-edit failure-handling gate

Before adding (or recommending keeping/staging) defensive validation, a catch,
fallback, retry, failure flag, sentinel, or retention path, trace the concrete
caller and backend and record briefly in the task's repository Markdown record:

- **Reachability:** cite the caller/backend contract or observed runtime
  behavior. A generic error return, fault injection, or existing guard does not
  prove reachability under valid use.
- **Classification:** separate programmer precondition violation, unexpected
  required-operation failure, device loss, and expected operational outcome.
- **Response & owner:** pick a defined response at the earliest owning boundary
  (follow the fatal-failure stopping rule below). No indefinite retention,
  invented completion values, or speculative recovery.
- **Normal-path cost:** note added queries, allocations, locks, branches, or
  state, and why setup-time checks or debug assertions cannot cover it.

Flag unproven defensive machinery for removal. When selectively staging, do not
pull in dependencies referenced only by unproven defensive code.

## Required review evidence gate

Before reporting a C++ implementation, cleanup, or review complete, verify the
final source (not just the latest diff) using `.agents/skills/review-code/SKILL.md`
and keep evidence in a repository Markdown review record:

- **Scope & snapshot:** reviewing a utility/file covers its entire
  implementation; a changed feature covers its connected production path from
  entry points through side effects and lifecycle. For staged reviews, inspect
  index blobs and distinguish them from the working tree.
- **P0 structural gate (blocking before behavioral review or validation):**
  publish a function inventory table covering every function, export, method,
  retained function, and anonymous callback in scope:

  | file/symbol (including anonymous callbacks) | production owner/callers | consumed outputs | single-use status | disposition | concrete boundary justification if retained |
  | --- | --- | --- | --- | --- | --- |

  Dispositions: `inline`, `localize`, `remove`, or `retain`.
  - **Classify API boundaries first:** public APIs and compatibility overloads
    are not private helpers. Do not fold/remove them based on workspace caller
    counts; preserve them unless an explicit migration is requested.
  - **Locality first:** single-use private helpers must be inlined. Reuse
    within one enclosing function uses a local lambda; broader-scope helpers
    require callers in at least two distinct enclosing functions.
  - **Code travel & dead paths:** flag single-use forwarding layers, test-only
    options, fixed policy disguised as config, duplicate facilities, discarded
    outputs, and unreachable/blocked branches (keep explicit unsupported-event
    rejection). Multiple wrappers calling one helper do not justify it; re-run
    caller/output review after simplifying.
- **Behavioral & style checks:** inspect early/default/empty returns, catches,
  ignored errors, Release behavior, DRY, ownership/lifetime, designated
  initializers (flag avoidable zero-init-then-assign), domain-bearing numeric
  and string literals, and every section below.
- **Completion rules:** mark each item `Pass`, `Needs comment`, `Not reviewed`,
  or `N/A` (with reason). Builds/tests never establish style compliance or clear
  missing coverage. Violations need location, rule, consequence, and fix. Do not
  call code compliant while findings or `Not reviewed` items remain.

## Style and readability

### Formatting
- Format with `.clang-format` (Google-derived, 2-space indent, C++20). Treat
  120 columns as a readability target (`ColumnLimit: 0`).
- Preserve include groups and include direct dependencies. Use explicit
  relative paths for quoted project headers (`./`, `../`); keep system/vendor
  headers in angle brackets on configured include paths.
- Use braces for all conditional work; single-line `if` may omit braces only
  for immediate control transfer (`return`, `break`, `continue`, `throw`).
- No `goto`. Prefer positive `if`/`else` conditions without empty branches;
  mark rare intentional no-ops with `// No-op: ...`.
- Use `?:` only for value selection, never side effects or object-selection
  chaining like `(cond ? a : b).Run()`. Parenthesize ambiguous ternaries and
  ternary initializers/assignments.
- Prefer `switch` over long `if`/`else if` chains on discrete values.

### Readability
- Compare float-backed Booleans explicitly with `== 0.f` or `== 1.f`, never
  thresholds, epsilons, or generic nonzero checks.
- Name primitive-keyed maps for their role and key domain (e.g.,
  `registrations_by_shader_hash`).
- Do not introduce `using` aliases merely to shorten concrete container types;
  keep aliases only for external API contracts or template/type machinery.

### Files and implementation boundaries
- Keep `#include` directives at file scope in C++ and HLSL (never inside
  functions or control-flow blocks).
- No `.inl` files. Avoid forward declarations unless required (e.g., recursion)
  with an adjacent comment explaining why.
- Reserve `.cpp` for binary entry points; put reusable C++ implementation in
  `.hpp` (no matching `.hpp`/`.cpp` split pairs). Use `.h` for shared C++/HLSL
  layouts and generated/embedded assets.
- Keep game entry-point implementation in its anonymous namespace; shared
  utilities under `renodx::utils::<feature>`; reusable mods under
  `renodx::mods::<feature>`. Keep game-specific hashes/slots in game adapters.

### Naming and linkage
- `PascalCase` for types, aliases, functions, methods; `snake_case` for
  namespaces, files, variables, members, parameters, and local constants;
  `UPPER_SNAKE_CASE` for namespace/class constants and enumerators.
- Use `indexes` / `INDEXES`, not `indices` / `INDICES`.
- Use `internal` for private implementation namespaces (not `detail`).
- In implementation headers, use `static` for per-binary state/callbacks and
  `inline` for shared header interfaces/linkage. Process-wide state belongs in
  `cross_addon::Shared<T>`. Preserve external API names exactly.

### Magic numbers and strings
- Do not encode domain meaning in unexplained numeric or string literals. Name
  timing/unit conversions, tuning thresholds, format signatures, header/record
  sizes, field offsets, flag bits/masks, alignment requirements, protocol/ABI
  identifiers, and behavior-selecting strings with `constexpr` constants or
  appropriately typed enums. Prefer existing SDK, API, or specification names
  when available rather than inventing parallel definitions.
- Names must express meaning (and units when applicable), not merely spell out
  the value (e.g., `NS_PER_NT_TIMER_TICK` or `HIGH_RES_TIMER_FLAG`, not
  `VALUE_100` or `BIT_1`). Represent byte signatures as readable bytes or
  FourCCs when practical rather than opaque endian-packed integers, and keep
  byte order explicit when decoding them.
- Scope each authoritative constant to its narrowest owner: public sentinels
  and ABI constants beside their public API, format-wide layout constants with
  that format, shared values in one authoritative definition, and one-flow
  math or tuning details local to that flow. Follow the constant naming rules
  above; do not create a generic constants registry or extract every literal
  into a separate file.
- Ground binary-layout, hardware/OS, and protocol constants in an identified
  specification, SDK contract, or measured/verified evidence. Cite non-obvious
  origins, units, or tuning rationale beside the definition or in directly
  related documentation; giving a guessed value a name does not make it
  established fact.
- Ordinary arithmetic and control-flow values (such as `0`, `1`, `2`, or a
  byte's bit width) need no named constant when their meaning is immediately
  clear. Human-facing UI labels, log messages, and one-off diagnostic text are
  not magic strings. Do not replace clear code with redundant constants merely
  to eliminate literals.

### Comments
- Use Doxygen comments only for ambiguous/non-obvious contracts, placed
  immediately above the declaration/definition. Match boolean names to their
  contract (e.g., `TryConfigureLoadRetry` when returning success).
- Explain *why*, invariants, external constraints, or ordering — not obvious
  statements. Keep durable investigation history in Markdown docs.

### Initialization and declaration scope
- Prefer aggregates with default member initializers and designated initializers
  in declaration order (including nested aggregates like `.Info = { .Type = ... }`).
  Avoid zero-initializing and immediately assigning known fields unless an API
  or union layout prevents designated initialization.
- Declare variables inline at first meaningful use in the narrowest scope.
  Use explicit `if`/`else` when preferred and fallback branches do different
  work, initializer statements in `if`/`switch`/range-for, and named
  intermediates when nested calls obscure execution order.
- Do not compute values before the conditional that guards their use (defer
  queries, lookups, and derived predicates inside the branch or short-circuit
  expression). The only exception is an intentionally targeted hot path tuned
  for CPU cache or branchless execution (comment why).
- Construct values directly at call/return sites unless mutated, reused, or
  materially clarifying.

## Engineering practices

### Design and reuse
- DRY means one authoritative source of truth per behavior, invariant, or
  policy — not extracting every similar snippet. Keep small duplication over
  unnecessary indirection.
- Consolidate parallel maps that share the same key domain into one map keyed
  to a value struct, avoiding duplicate key storage, hashing, and lookups. Keep
  maps separate only when distinct lock granularity, independent lifetimes, or
  hot/cold separation genuinely requires it.
- No empty/stateless `struct`/`class` just to group functions; use free
  functions in the narrowest namespace.
- Private helper rule (after classifying public APIs): require >= 2 call sites;
  use a local lambda when all callers share one enclosing function; broader
  scope requires >= 2 distinct enclosing functions. Exempt: external entry
  points, callbacks, virtual overrides, and indirect uses.
- Prefer existing RenoDX abstractions and keep shared APIs narrow (standard or
  ReShade types rather than backend transaction/error internals).

### Standard C++ and platform APIs
- No `std::bit_cast` (breaks x86 when converting 64-bit handles to pointers).
  Use `std::uintptr_t` for handle/pointer conversions and `std::memcpy` with
  size checks for representation copies. No aliasing-unsafe casts or union punning.
- Prefer standard C++ library types, RAII, `std::error_code`, and fixed-width
  integers for storage, hashing, binary layout, and ABI widths. Keep Win32, COM,
  DirectX, Detours, and vendor SDK types at their required boundaries.

### Failures and invariants
- No `(void)` casts to discard results or silence warnings. Use `[[nodiscard]]`
  where callers must inspect results and `[[maybe_unused]]` for unused params.
- Log concrete failures for violated invariants or failed core operations (debug
  output before logging is ready). Propagate failures or stop the affected
  feature; no silent returns, indefinite retries, or partially initialized
  usable state.
- Process termination (`std::terminate`, `abort`) is a rare last resort. Guard
  escaping exceptions across global init and `noexcept` boundaries.
- Assert programmer invariants and unexpected failures (keeping required work
  and logging outside `assert` expressions). Do not assert expected outcomes
  or accepted API sentinels. In Release, keep diagnostics and propagate/stop
  without proceeding with dependent work.
- Trust established internal contracts: validate at setup/construction instead
  of repeating COM queries, locks, or wrapper discovery on hot paths.
- **Fatal-failure stopping rule:** device removal/loss is fatal to rendering
  on that device. Log/assert at the origin and stop or propagate — do not add
  synthetic retirement values (`UINT64_MAX`), duplicate poison flags, caller
  catch layers, indefinite retention, or speculative recovery/drain subsystems.

### Parameters, ownership, and lifetime
- Non-modified nontrivial inputs by `const&`; mutable/output/optional borrowed
  arguments by pointer (`nullptr` for absence); cheap scalars and intended
  copies by value. Avoid non-const references except required API/callback
  signatures.
- Keep ownership explicit and attach/detach, register/unregister, create/destroy,
  and install/uninstall paths symmetrical. Never retain pointers, references,
  spans, or iterators past their lifetime.

### Concurrent state
- Use structured bindings (`const auto& [device, feature]`) instead of `.first`
  and `.second` in map callbacks and range-for loops.
- Use atomics only for isolated independent state. Group coupled fields in a
  state struct with an owned `std::shared_mutex` (or `platform::SharedMutex`)
  placed first.
- Prefer `utils::data::Parallel{Flat,Node}HashMap` (module-local) or
  `cross_addon::parallel_{flat,node}_hash_map` (cross-addon) with
  `std::shared_mutex` and callback-scoped access (`if_contains`, `modify_if`,
  `lazy_emplace_l`, `erase_if`) over an ordinary map paired with an external
  mutex.
  - Use **flat** maps when access stays inside callbacks or copies values out.
  - Use **node** maps when callers retain pointers across unrelated insertions/rehashes
    during a read-only lifecycle phase (note: sub-allocations like `std::vector`
    elements can still relocate if mutated).
- Prefer `renodx::utils::platform::SharedMutex`, `renodx::utils::platform::Mutex`
  (alias to `SharedMutex`), and `renodx::utils::platform::ConditionVariable`
  (direct 8-byte Win32 `SRWLOCK` / `CONDITION_VARIABLE` wrappers that avoid
  MSVC `std::mutex`'s ~80-byte DLL-call path and `std::condition_variable_any`'s
  heap-allocated internal mutex) for nonrecursive synchronization, including
  exclusive-only state. Existing `std::shared_mutex` uses remain valid (also
  `SRWLOCK` on Windows/MSVC STL). Reserve `std::mutex` for APIs that require it
  (e.g., `std::condition_variable`), and recursive locks where reentrancy is
  required.
- Default to `std::scoped_lock` for scope-long exclusive locks (zero overhead
  vs `std::unique_lock`'s pointer, ownership flag, and destructor branch).
  Reserve `std::unique_lock` for condition-variable waits, early `.unlock()`,
  `std::defer_lock`/`std::try_to_lock`, or ownership transfer. Use
  `std::shared_lock` for read-only shared access.
- Keep lock scopes small; never invoke unknown callbacks while holding a lock
  unless explicitly guaranteed safe.

### Cross-addon safety
- Share process-wide state through `cross_addon::Shared<T>` using
  `cross_addon` containers/strings (never `std::vector`/`std::string`/standard
  maps reachable from shared state).
- Treat every UUID/GUID as one binary contract. Change the GUID whenever layout,
  field types, nested structs, or callback argument layouts change. Remove
  obsolete fields/tombstones instead of keeping legacy ABI padding, and rebuild
  affected consumers together.
- Treat each module's ReShade event and RenoDX callback registrations as fixed
  between load and unload (do not add dynamic-registration locks for normal
  rendering unless explicitly required). Coordinate ownership via handler
  election, balance unregistration before unload, and copy data across module
  boundaries unless a shared allocator/lifetime contract applies.

### Change quality
- Keep test-only code, probes, and temporary discovery hooks out of production
  runtime paths (use test targets, or compile-gate behind `RENODX_TEST` /
  `#ifndef NDEBUG` including declarations, hooks, and call sites).
- Keep commits scoped to one invariant/capability. Do not mix generic utility
  changes with game-specific work unless the utility has no other buildable
  consumer.
- Validate with the smallest relevant target and focused test; broad
  shared-state/graphics/backend changes require real-API E2E tests (not mocks
  inventing event orders excluded by ReShade's contract; ReShade add-on API
  calls do not fire add-on events).
- Run `git diff --check` on affected files before committing.
