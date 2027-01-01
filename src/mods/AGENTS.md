# AGENTS: shared mod modules

Scope: shared modules in `src/mods/` that game-specific addons include and configure.

## Responsibilities

- Treat files here as shared infrastructure for multiple game mods.
- Preserve existing APIs unless the user explicitly asks for a migration.
- Check representative consumers under `src/games/` before changing public structs, callbacks, settings, or lifecycle behavior.

## Coding guidance

- Keep configuration data visible at call sites when it describes game-specific behavior.
- Avoid adding abstraction layers that only wrap one module or one caller.
- Prefer opt-in behavior and backwards-compatible defaults for shared settings.
- Keep ReShade addon registration and unregistration balanced across attach/detach paths.
- Follow `docs/CXX_STYLE.md` and `.agents/skills/review-code/SKILL.md` (including the P0 review evidence gate), respect ReShade add-on API non-recursion (root `AGENTS.md`), and bump the GUID/UUID for any cross-addon shared ABI changes.

## Verification

- Build at least one affected game target that consumes the changed module.
- For runtime ReShade hook, swapchain, or resource behavior changes, validate with focused E2E tests under `.agents/skills/graphics-runtime-testing/SKILL.md` (`build-test`) in addition to building an affected game target; reserve manual-only verification for game-specific behavior that cannot be reproduced deterministically.