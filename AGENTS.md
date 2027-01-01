# AGENTS: RenoDX repository guidance

The C++ authoring/style policy and P0 review evidence gate referenced in this
file apply only outside `src/games/**`. Game-local code follows its nested
guidance and domain/scaffold review, not that C++ style gate.

**ReShade add-on API calls do not fire ReShade add-on events.** Calls such as
`device->create_pipeline`, `device->destroy_pipeline`, and command-list API
methods do not invoke registered `init_pipeline`, `destroy_pipeline`, or bind
callbacks. Never infer event recursion or lifecycle notifications from these
calls; account for their state changes explicitly when needed.

**Private data does not establish wrapper topology.** Multiple COM wrappers can
forward private-data access to the same underlying object. Finding a marker or
stored proxy pointer through an interface does not prove that interface's layer,
wrapper order, adjacency, or wrapping direction. A live, correctly maintained
marker establishes an association, not a chain edge. Require a documented
per-layer unwrap/GetNext contract, observed construction relationship, or verified
implementation evidence before claiming one interface directly wraps another.
Neither pointer equality nor matching COM identity proves wrapper order.
Review device/list/queue/heap compatibility separately; do not select a recording
boundary or claim a fully native interface from private-data lookup alone.

This file is the root, always-on guidance for AI coding agents. Keep it short. Put folder-specific rules in nested `AGENTS.md` files only when the subtree needs durable local rules.

## How AGENTS.md is layered

- Root `AGENTS.md` is the shared baseline for the repository.
- Nested `AGENTS.md` files apply to files under their directory; the closest/narrowest file should own conflicts.
- User chat instructions override repository instructions.
- Keep common policy here instead of repeating it in every nested file.
- Use nested files for folder-specific deltas such as shader naming, shared utility API constraints, skill-authoring rules, or per-game exceptions.
- Use workflow skills in `.agents/skills/` for task procedures; do not expand always-on `AGENTS.md` files with long workflow playbooks.

## Scoped guidance

**Many agents do not auto-load nested `AGENTS.md` files.** Before planning, reviewing, creating, or editing files under any directory below, explicitly read its matching `AGENTS.md` (and any deeper `AGENTS.md` along the path) based on the task context if it is not already loaded.

- `.agents/skills/AGENTS.md` — when authoring or maintaining files under `.agents/skills/**`.
- `src/games/AGENTS.md` — when working under `src/games/**` (game mod folders, shader naming, decompiled baselines, addon targets, manual verification, no game-local test harnesses).
- `src/mods/AGENTS.md` — when working under `src/mods/**` (shared mod feature modules).
- `src/shaders/AGENTS.md` — when working under `src/shaders/**` (shared HLSL shader library files).
- `src/utils/AGENTS.md` — when working under `src/utils/**` (shared C++ utility infrastructure and ReShade wrappers).

VS Code can auto-load nested files when `chat.useNestedAgentsMdFiles` is enabled in `.vscode/settings.json`, but never assume another client or review agent loaded them automatically.

## Workflow skills

Project workflow skills live under `.agents/skills/<name>/SKILL.md`. When a request matches one of these domains, read the matching skill before planning or editing:

- `setup-game-mod-dev` - starting or resuming game mod development, DevKit setup, build targets, links, and baseline verification.
- `streamline` - NVIDIA Streamline, DLAA, DLSS Frame Generation (DLSS-G), SDK deployment, temporal input discovery, and UI alpha / HUD-less capture.
- `swapchain-resource-analysis` - swapchain/output tracing, resource formats, `SwapChainPass`, proxy resources, SDR/HDR output state, and rejecting final-SDR inverse-tonemap approaches.
- `handle-sdr-tonemap-lut` - shader-side tonemap, hard clip, LUT/color-grade, RenoDRT, PsychoV, and HDR bridge work after target signals are proven.
- `analysis-graphing` - dark-theme plots, curve comparisons, hue sweeps, LUT statistics, and other analysis figures.
- `hdr-test-pattern-generation` - deterministic SDR/HDR ramps, charts, sweeps, color bars, and synthetic validation images.
- `bt2020-png-generation` - BT.2020/BT.2100 PQ PNG output, cICP/ICC signaling, and HDR PNG validation.
- `graphics-runtime-testing` - E2E graphics tests through real D3D9, D3D10,
  D3D11, D3D12, OpenGL, and Vulkan applications with ReShade loaded.
- `review-code` - evidence-based code/style review, helper caller inventory,
  failure-path audit, and final-source verification after implementation.

For human discoverability, `.agents/skills/README.md` summarizes the skills and their handoff boundaries.

## Global rules

- If a Windows CMake/compiler build cannot find SDK/MSVC headers (for example,
    `windows.h`, `excpt.h`, or `assert.h`), or lacks `INCLUDE`/`LIB`, promptly
    report the environment blocker and ask the user to fully restart VS Code
    from the appropriate Visual Studio Developer Command Prompt. A missing or
    stale inherited developer environment is a likely cause, not proof that
    the SDK is uninstalled. Stop build retries until the user has restarted;
    do not guess installation paths, hard-code SDK paths in runners, or change
    project configuration to compensate. Do not close VS Code yourself.
    Reference: https://code.visualstudio.com/docs/cpp/config-msvc
- Keep user-visible UI text concise and user-facing. Do not put engineering
    rationale, implementation details, or explanations of obvious UI states
    (such as disabled controls) in labels, tooltips, or help text. Put necessary
    engineering explanations in code-only comments, not the UI. Do not add
    tooltips merely to restate a control's label or enabled/disabled behavior.
- NEVER create, amend, squash, or otherwise rewrite a Git commit without explicit user approval for that operation. Discussion of a possible commit or saying an unpublished commit can be replaced does not constitute approval.
- NEVER force push or use any equivalent remote-history rewrite operation. Approval to commit does not grant approval to push; push only when explicitly requested.
- Before planning, reviewing, creating, or editing RenoDX-authored C++ under
    `src/`, read `docs/CXX_STYLE.md` in full and follow it. A reference to this
    guide in the prompt is not a substitute for loading its contents.
- Before reporting C++ changes or reviews complete, follow the required review
    evidence gate in `docs/CXX_STYLE.md` using `.agents/skills/review-code/SKILL.md`.
    Keep evidence in the task's repository Markdown record; builds/tests alone
    do not establish style compliance. Do not silently reduce a file-wide review
    to the most recent diff.
- Apply DRY by keeping each behavior, invariant, policy, and piece of authoritative
    knowledge in one clear source of truth. DRY does not mean extracting every
    repeated or similar-looking snippet. Preserve readable, local control flow;
    small duplication is preferable to a one-use abstraction, unnecessary
    indirection, or scattered implementation. Do not create matching `.hpp` and
    `.cpp` files merely to separate declarations from implementation.
- Before color-science or HDR/SDR analysis, naming, documentation, review, or edits, read `.github/instructions/color-science-terminology.instructions.md`. In particular, use **luminance/relative luminance** for linear-light $Y$, **luma** for nonlinear $Y'$, and never call linear RGB residuals or distance from $Y$ **chroma**.
- Preserve public APIs: do not fold them into callers, remove them, or narrow
    their visibility because repository searches find zero or one caller, or
    because all observed calls belong to one function. Public API changes require
    an explicit migration request. Classify the API boundary before applying
    helper reuse rules; uncertain external usage is not evidence of a private helper.
- Version UUID/GUID-backed shared ABIs by changing the GUID whenever their
    layout or binary contract changes, including appended fields and changes to
    structures passed through shared callbacks. Do not preserve obsolete fields,
    inert callback slots, padding tombstones, or declarations for legacy ABI
    compatibility. Remove them and change the affected shared ABI's GUID instead.
    Rebuild affected consumers together; do not assume old and new GUID versions
    coordinate shared state. See `docs/CXX_STYLE.md` for cross-addon requirements.
- Keep changes small and scoped to the folder or subsystem requested.
- Do not change global CMake presets, CI workflows, vendored dependencies, or external submodules without explicit approval.
- Prefer existing project abstractions over new framework-style layers.
- For C++ and HLSL, private implementation helpers require callers in at least two distinct enclosing functions; reuse within one function belongs in a local lambda, and single-use helpers must be inlined regardless of length or complexity. Externally required entry points, callbacks, virtual overrides, and indirect uses are exempt.
- Do not introduce named single-use locals that are only passed to the next call or immediately returned; construct the value at the call/return site unless the local is mutated, reused, or materially clarifies the code.
- For C++ parameters, use pointers for modifiable/out values and `const&` for non-modified inputs that should not be copied; avoid non-const references except established callback/API signatures.
- Validate changes with the smallest relevant build target or manual verification path.


