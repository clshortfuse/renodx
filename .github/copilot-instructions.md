# Copilot Instructions for RenoDX

Use `AGENTS.md` as the primary repository guidance. **Do not assume nested `AGENTS.md` files are auto-loaded** — explicitly open and read the matching nested `AGENTS.md` for every touched subtree (see `## Scoped guidance` in `AGENTS.md`) before acting or reviewing.

For workflow-specific RenoDX tasks, use `.agents/skills/README.md` to find the matching skill and read its `SKILL.md` before acting.

When performing a Copilot code review, apply the RenoDX review checklist in `.github/instructions/renodx-code-review.instructions.md` and the review-focused skill in `.github/skills/code-review/SKILL.md` when available. Do not leave a code review without a `RenoDX review checklist` section in the review body; mark each relevant checklist item as `Pass`, `Needs comment`, or `N/A`, and leave actionable comments for every `Needs comment` item.

Review for RenoDX domain correctness and PR hygiene, not just buildability. Specifically watch for:
- the **blocking shader reviewability gate** (stripped or rewritten decompiled shaders without original bodies and `// CUSTOM:` markers);
- generic-template/scaffold baggage and blanket, un-scoped `resource_upgrade_infos`;
- silent legacy Daniele defaults (`ToneMapPass` without `NEUTWO` / modern `shared.h` setup) or ungated `RENODX_GAMMA_CORRECTION` in SDR/Preset Off;
- hand-rolled shader math duplicating `src/shaders/` or NaN-unsafe `pow`/negative-channel math;
- failing to preserve the vanilla/default look, treating HDR as extra contrast/saturation, clipping HDR through an SDR LUT without a proven bridge, or implementing final-frame inverse tonemapping;
- unjustified scRGB defaults instead of HDR10 with an SDR/HDR toggle (while distinguishing native-HDR mods from SDR-to-HDR proxy mods);
- missing runtime/visual verification evidence per `docs/MAKING_MODS.md`;
- non-concise or jargon-heavy UI labels/tooltips, `Paper White` terminology (use `Game Brightness` / `UI Brightness`), or unrelated core, scratch, `.dev/`, `.cso`, or game-local test-harness files in mod PRs.

Comments should be actionable and pattern-oriented; references to other mods should point to specific proven techniques, not imply the whole mod is authoritative.

Follow the nested `AGENTS.md` file for the folder being edited:

- `src/games/AGENTS.md` for game mod folders, shader naming, decompiled baselines, addon targets, manual verification, and no game-local test harnesses.
- `src/mods/AGENTS.md` for shared mod feature modules.
- `src/shaders/AGENTS.md` for shared HLSL shader library files.
- `src/utils/AGENTS.md` for shared C++ utility infrastructure and ReShade wrappers.

Keep this file short to avoid duplicating scoped instructions.