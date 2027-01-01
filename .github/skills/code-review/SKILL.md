---
name: code-review
description: "RenoDX pull request code review checklist for decompiled shader reviewability, generic-template baggage, scoped resource upgrades, unused settings and callbacks, modern NEUTWO/PsychoV defaults, library reuse and NaN safety, shader organization and permutation coverage, HDR/SDR and native-HDR pipeline checks, neutral defaults, tonemap/LUT domains, UI/color-science terminology, PR scope/metadata hygiene, and runtime verification evidence. Use when performing Copilot code review or auditing copied mod scaffolds."
---

# RenoDX Code Review Skill

The C++ authoring/style policy and P0 evidence gate referenced below apply only
outside `src/games/**`. Game-local changes still receive the domain and scaffold
review below; do not require the C++ style gate for them.

Start with [the general review workflow](../../../.agents/skills/review-code/SKILL.md)
for source inspection and the required C++ review evidence gate. This skill owns
the additional PR/domain checks below; they do not replace helper, failure-path,
readability, or lifecycle audits. Keep one review record for both workflows.

Use this skill when reviewing RenoDX pull requests. Apply it together with root `AGENTS.md`, the nearest nested `AGENTS.md` (explicitly read it — do not assume nested files are auto-loaded), `.github/instructions/color-science-terminology.instructions.md`, `docs/MAKING_MODS.md`, `.agents/skills/swapchain-resource-analysis/SKILL.md`, and `.agents/skills/handle-sdr-tonemap-lut/SKILL.md` when relevant.

Before reviewing any RenoDX-authored C++ under `src/`, read
`docs/CXX_STYLE.md` in full and review every touched C++ region against it. Do
not rely on summaries in `AGENTS.md`, scoped instructions, or prior knowledge of
the guide. Treat style-guide violations as review findings even when the code
builds and passes formatting checks.

## Review stance

Copilot review should comment when a PR is technically buildable but violates RenoDX HDR behavior. Do not let a PR pass silently just because it compiles if the mod changes the default look, clips HDR through SDR, or treats the final swapchain frame as an HDR source.

Review comments should be helpful and actionable: name the risky behavior, explain the missing proof or invariant, and suggest a concrete RenoDX pattern to employ. Mentioning another mod can be useful when pointing to a specific file, bridge, or technique, but do not assume every existing mod is high quality or treat a mod name as proof by itself.

Every Copilot code review must include a `RenoDX review checklist` section in the review body. Do not leave a review without the checklist. Mark each relevant item as `Pass`, `Needs comment`, or `N/A`; leave actionable comments for every `Needs comment` item.

## Blocking shader reviewability gate

Apply the **Blocking shader reviewability gate** in [renodx-code-review.instructions.md](../../instructions/renodx-code-review.instructions.md) and the baseline rules in `src/games/AGENTS.md`: verify that original decompiled shader bodies and identifiers are retained with narrow, `// CUSTOM:`-marked edits. If originals are stripped or replaced with a hand translation or broad rewrite, report a blocking reviewability limitation near the top of the review, mark original-behavior preservation **Not reviewed** and the reviewability checklist item **Needs comment**, and do not approve shader correctness on the replacement alone.

## Required review checklist

- Original shader baselines are retained and custom changes are traceable (`// CUSTOM:`); stripped or rewritten decompiled shaders are reported as a blocking reviewability limitation, not assumed correct.
- PR scope, hygiene, and metadata are tidy: mod PRs stay scoped to the target game plus justified shared support, contain no scratch/`.dev/` dumps, `.cso` binaries, or game-local automated test harnesses (`src/games/AGENTS.md`), and include accurate `metadata.json` when adding/updating a mod.
- Shader files are cleanly organized (`{OPTIONALNAME_}{CRC32}.{TARGET}.hlsl` with descriptive prefixes or pass/feature folders, not bare hashes dumped at mod root), factor reused custom math into local `.hlsli` includes instead of copy-pasting large blocks across shaders, and address relevant shader permutation families.
- Scaffold capabilities and resource upgrades are justified: apply the scaffold audit in `.github/skills/code-review/SKILL.md`; retained backends, callbacks, settings, shared fields, proxy shaders, compatibility flags, and scoped `resource_upgrade_infos` have game-specific evidence and real consumers (no unexplained generic carryover or blanket un-scoped format upgrades).
- Dead and ineffective code is assessed using the general review workflow (`.agents/skills/review-code/SKILL.md`), including feature activation, observable consumers, and API/ABI boundaries.
- Modern RenoDX library primitives and NaN-safe math are used: relies on `src/shaders/` (`renodx::draw`, `renodx::tonemap`, `renodx::color`, `renodx::lut`) rather than hand-rolled/duplicated color or tonemap math; explicitly configures modern tonemapping (`NEUTWO` or an explicit PsychoV version with `peak_before_gamma`, `RENODX_TONE_MAP_CLAMP_PEAK = -1.f`, and SDR/Preset-Off-gated `RENODX_GAMMA_CORRECTION`) rather than silently inheriting legacy Daniele defaults; uses `*Safe` power/gamma functions and guards negative channels/luminance before gamut compression.
- UI text, settings, and color-science terminology are clean: labels/tooltips are concise and user-facing without engineering jargon (root `AGENTS.md`), follow `.github/instructions/color-science-terminology.instructions.md` (`Game Brightness`/`UI Brightness`, never `Paper White`; `luminance` vs. `luma` vs. `chroma`), and gate HDR-only controls appropriately when SDR output or native `!swapchain_is_hdr` is active.
- Defaults preserve the original/vanilla look as closely as practical; extra HDR look, contrast, saturation, or brightness is opt-in.
- Preset Off/reset and Vanilla/0 behavior are clear; Preset Off restores true vanilla as closely as practical (including gating `RENODX_GAMMA_CORRECTION` off), and Vanilla/0 is not treated as full Off if grading/effects remain active.
- The PR does not implement final-frame inverse tonemapping from a completed SDR swapchain/backbuffer.
- Tonemap/LUT shaders prove the `untonemapped`, `neutral_sdr`, and `graded_sdr` signals used by `ToneMapPass` or `UpgradeToneMap`.
- `ToneMapPass`, PsychoV, and other tonemappers receive linear input; encoded/gamma/sRGB/PQ values are decoded before tonemapping.
- Vanilla LUT paths prove their domain, sampling, masks/strength/scaling, and HDR bridge/reconstruction strategy.
- Hard clips, `saturate`, UNORM writes, or lower-format copies do not destroy HDR range or wide-gamut negative channels before HDR-critical work is complete, except scoped Vanilla/0 resource-clamp emulation.
- Output path matches the game's actual pipeline: for SDR-to-HDR proxy mods, `SwapChainPass` is thin final output encoding for a proven intermediate and prefers HDR10/PQ with a synchronized SDR/HDR toggle (scRGB only for rare justified cases); for native-HDR mods, proxy-only checks are marked `N/A` and PQ/scRGB round-trip fidelity, wide-gamut/negative-luminance safety, UI/scene brightness separation, and HDR-conditional UI gating are verified instead.
- Runtime verification evidence matches `docs/MAKING_MODS.md`: distinguishes compilation or HDR signaling from proven in-game/resource/Lilium validation, and states remaining unverified gaps honestly.
- Review comments are helpful and actionable: each issue explains the risky behavior or missing proof and suggests a concrete RenoDX pattern.

## Must-comment issues

Leave a review comment when changed code does any of the following:

- Copies generic-template capabilities without game-specific evidence. Apply the
  scaffold audit below; do not excuse unused backend paths because they compile
  or are normally unreachable.
- Makes the default output more contrasty, more saturated, brighter, or more stylized than vanilla without an explicit opt-in slider or named preset such as `HDR Look`.
- Uses HDR headroom as a reason to redesign the image instead of matching the original/vanilla look as closely as practical at default settings.
- Starts from the completed SDR swapchain/backbuffer and applies an inverse curve, peak-nits multiplier, AutoHDR/RTX HDR/ReShade-style expansion, or similar final-frame heuristic.
- Feeds an SDR LUT from a hard-clipped/log-shaped HDR or pre-LUT scene signal (`saturate`, `min(max(...), 1)`) and then uses the sampled LUT result as output or `graded_sdr` without a matching explicit `neutral_sdr` or reconstruction. Two-argument `ToneMapPass(untonemapped, graded_sdr)` is not enough proof when the LUT input was a different clipped SDR baseline.
- Treats a hard clip or `saturate` neutral as a complete LUT bridge when the clip collapses saturated highlights to white or wrong hues. For visible hard-clip-to-LUT behavior, expect Wobbly Life-style max-channel/gamut compression and reconstruction or Silksong-style selective hue/saturation clip emulation.
- Leaves a game LUT as an afterthought: a raw sample, skipped LUT, or unchanged sampler path may be valid vanilla preservation, but review should check for missing LUT-domain proof, `renodx::lut::Config` setup, strength/scaling, masks/blends, SDR bridge, or HDR reconstruction.
- Assumes a raw LUT sample is enough when the vanilla path uses packed 2D sampling, tetrahedral sampling, masks, strength, scaling, generated LUTs, user LUTs, sRGB/gamma domains, PQ/HDR/log domains, or multiple LUT draws.
- Assumes a vanilla SDR LUT uses linear input without proof. Most vanilla LUTs are sRGB/gamma-domain; encoded values must not be fed directly into `ToneMapPass` or any tonemapper.
- Uses raw `saturate(untonemapped)` or an equivalent hard clip of the HDR source as `neutral_sdr`, a LUT bridge, or proof that a hard-clip/no-tonemap path is handled. This does not include a Vanilla/0 path deliberately emulating the original RGBA8U/UNORM resource clamp after a resource upgrade.
- Feeds encoded/gamma/sRGB color into `ToneMapPass`, PsychoV, or another tonemapper instead of decoding to linear first.
- Treats `ToneMapPass` with `RENODX_TONE_MAP_TYPE == 0` / Vanilla as a full Off preset while user grading, HDR-look controls, or custom effect overrides remain active.
- Replaces a real upstream signal with `ToneMapPass` or PsychoV without preserving required vanilla presentation effects such as exposure, bloom, fades, vignette, LUT masks, grade strength, or output-domain expectations.
- Adds `saturate`, `min`/`max`, UNORM resolves, or lower-format copies before HDR-critical work is complete, destroying values above SDR white, negative channels, or precision. Do not confuse this with a vanilla `saturate` after an already-tonemapped value that only trims small overflow, or a Vanilla/0 path that restores the original RGBA8U/UNORM clip after a resource upgrade.
- Uses `SwapChainPass` on a final SDR buffer as if it proves HDR. `SwapChainPass` is valid final encoding only after a high-precision intermediate or real pre-SDR signal is proven.
- Defaults to scRGB or a floating-point swapchain output without a rare-case justification, or omits an SDR/HDR output toggle when an HDR10/PQ path is viable. A float proxy/intermediate is not by itself a reason to expose scRGB as the primary output mode.
- Lets unrelated files creep into a mod PR: scratch files, `.dev/` dumps, `.cso` binaries, game-local automated test harnesses (`src/games/AGENTS.md`), generated/debug artifacts, unrelated global CMake/CI/vendor changes, core/shared utility edits without a clear dependency, or changes from another game/mod. Multiple commits are fine, but the PR and each commit group should be coherent and reviewable.
- Leaves `ToneMapPass(...)` on silent legacy Daniele defaults (`RENODX_RENO_DRT_TONE_MAP_METHOD` unset, inheriting `0.f` / `contrast = 1.1f` / `dechroma = 0.5f`), introduces legacy `tonemap::config::Apply` or raw `UpgradeToneMap` in a new mod, leaves `RENODX_GAMMA_CORRECTION` active in SDR output or Preset Off, or omits `peak_before_gamma` when pairing direct PsychoV with output gamma correction.
- Hand-rolls or duplicates HLSL color, transfer, or tonemap math (e.g., inline `ACESFitted`, `Reinhard`, sRGB/PQ encode/decode, BT.709/BT.2020 matrices, ad-hoc rolloffs) instead of `src/shaders/` (`renodx::draw`, `renodx::tonemap`, `renodx::color`, `renodx::lut`), uses raw `pow`/sqrt on potentially negative wide-gamut RGB instead of `*Safe` functions, or omits negative-luminance guards before gamut compression.
- Dumps bare `0xHASH.ps_*.hlsl` files at the mod root without descriptive prefixes or pass/feature subfolders, copy-pastes large custom math blocks across shaders instead of factoring a game-local `.hlsli` include, or patches a single shader permutation while leaving sibling variants unaddressed without explanation.
- Ships blanket, un-scoped `resource_upgrade_infos` (e.g., upgrading every `r8g8b8a8_typeless` without usage, size/aspect-ratio, or pass proof), cargo-cults swapchain/cloning flags (`force_borderless`, `swapchain_proxy_compatibility_mode`, `use_resource_cloning`), or mixes direct `shader_injection.*` reads with `shared.h` macro conventions.
- Uses engineering jargon in UI labels/tooltips (root `AGENTS.md`), uses `Paper White` instead of `Game Brightness`/`UI Brightness` or misuses `luma`/`luminance`/`chroma` (`.github/instructions/color-science-terminology.instructions.md`), omits or leaves placeholders in `metadata.json`, or fails to gate HDR-only controls when SDR output or native `!swapchain_is_hdr` is active.
- On native-HDR mods, breaks PQ/scRGB domain round-trips, loses UI/scene brightness separation, exposes HDR controls while `!swapchain_is_hdr`, or fails to protect against negative luminance in wide-gamut math. (Do not demand a `SwapChainPass` proxy or SDR/HDR toggle when the game already outputs native HDR10.)
- Claims completion from compilation, addon load, or an HDR display signal alone without the hash, resource, Lilium, or in-game validation evidence required by `docs/MAKING_MODS.md` (or without explicitly stating what remains unverified).

## Scaffold audit for new or substantially copied mods

Require the **Required scaffold capability inventory** in
[`setup-game-mod-dev`](../../../.agents/skills/setup-game-mod-dev/SKILL.md).
That section owns the inventory format and selection/removal procedure; do not
maintain a second capability policy here.

Inspect the complete added addon and its includes/shared fields/proxy shaders,
not only changed hashes or custom HLSL. Compare claimed API support in metadata
and the PR with retained backend paths. Trace settings to actual consumers and
callbacks to registrations and work performed. Search hits such as `opengl`,
`custom_flip_uv_y`, parsers, and extra proxy entries are leads, not findings by
themselves: establish whether the game actually needs them.

For each unexplained capability, comment with its symbol/location, the stated
game/API contract, the unnecessary maintenance or runtime behavior, and a
coherent removal suggestion covering registrations, fields, and consumers.
Alternatively request evidence and validation for the additional supported path.
Do not demand removal of genuinely supported OpenGL/multi-API behavior.

Missing evidence must not receive Pass. Use `Needs comment` in the domain
checklist and identify the unresolved capability; retain `Not reviewed` in the
source-review record for checks not performed. A clean build does not satisfy
this gate. Existing mods and generic itself are references, not exemptions.

## Expected review evidence

Prefer comments that identify the missing proof or preservation step:

- Which signal is the real `untonemapped`, `neutral_sdr`, or `graded_sdr` source?
- Where does vanilla clamp, tonemap, LUT, color grade, or encode to SDR?
- Does the default path match original SDR black, midgray, highlight rolloff, saturation, and grade?
- Is visual augmentation opt-in through sliders/presets, or baked into the baseline?
- Does the LUT bridge compress/map to the LUT's SDR domain instead of simply clipping, then preserve the vanilla LUT result while reconstructing HDR/reference range?
- Immediately before each vanilla LUT sample, is the input hard-clipped by `saturate`, `min(max(...), 1)`, or an equivalent log shaper? If so, does the PR avoid raw hard clip as a `neutral_sdr` substitute and instead use an engineered LUT-domain proxy, reconstruction path, or proven reference baseline?
- Is the `saturate` before/after a tonemap or inside Vanilla/0 resource-clamp emulation? Trimming small overflow after a vanilla tonemap or preserving the original RGBA8U/UNORM clamp in Vanilla/0 is expected; clipping `untonemapped`/HDR before a LUT or `ToneMapPass` is the problem.
- If hard clipping feeds a LUT, what preserves hue and saturation that would otherwise clip to white or wrong hues: max-channel/N2 scaling, gamut compression, selective hue/saturation clip emulation, or another proven bridge?
- Does replacement LUT sampling use `renodx::lut::Config`/`renodx::lut::Sample` or explicitly justify direct `Texture.Sample` to preserve exact vanilla addressing?
- Is LUT centering/half-texel/packed-strip addressing preserved as sampling fidelity without being mistaken for the vanilla grade itself?
- Are LUT inputs/outputs in their proven domain, usually sRGB/gamma for vanilla SDR LUTs, and decoded back to linear before `ToneMapPass`?
- If `ToneMapPass` runs with Vanilla/0, is that intentionally using the vanilla process as the tonemap while allowing user grading, and is there a Preset Off/reset path to true vanilla as closely as practical?
- If the PR uses PsychoV on a game with a LUT, does it use a modern bridge like Starfield/Wobbly Life: move PsychoV output into neutral SDR/LUT space, apply the grade, then reconstruct before final output?
- Do resource formats preserve values above `1.0`, negative channels when needed, and precision until final output?
- If another mod is cited as an example, is the cited pattern specific and relevant, rather than implying the whole mod is authoritative?
- Does the output path prefer HDR10 with a clear SDR/HDR toggle, synchronized color space, and injected output preset? If scRGB is used, what rare compatibility or integration reason requires it?
- Does the changed-file list match the PR's mod scope? Are core/shared files, generated files, scratch/debug artifacts, and unrelated game folders justified by the implementation?
- Are multiple commits sensibly organized by topic, or do they mix unrelated cleanup/core changes with the mod work?
- Does `shared.h` explicitly select `NEUTWO` (or an explicit PsychoV version with `peak_before_gamma`), `RENODX_TONE_MAP_CLAMP_PEAK = -1.f`, and SDR/Preset-Off-gated `RENODX_GAMMA_CORRECTION` instead of relying on legacy Daniele library defaults?
- Does custom HLSL reuse `src/shaders/` helpers, use `*Safe` power/gamma calls, guard negative channels/luminance before gamut compression, and live in a shared game-local `.hlsli` when reused across multiple shader variants?
- Are shader files organized descriptively (`{OPTIONALNAME_}{CRC32}.{TARGET}.hlsl` or pass/feature subfolders), free of `.dev/` dumps, `.cso` binaries, and game-local test harnesses, and accompanied by accurate `metadata.json`?
- For `resource_upgrade_infos`, what usage, format, size/aspect-ratio, and pass evidence narrows the upgrade scope? For native-HDR mods, are PQ/scRGB round-trips, UI/scene brightness separation, and `swapchain_is_hdr` UI gating verified?
- Does the PR distinguish build/signal checks from proven in-game, resource, and Lilium validation per `docs/MAKING_MODS.md`, and list any unverified gaps?

## Correct directions to suggest

- Use `renodx::draw::ToneMapPass(untonemapped, graded_sdr, neutral_sdr)` when the vanilla neutral baseline must be explicit.
- Use `ComputeUntonemappedGraded(...)` or a current graded `ToneMapPass` path instead of direct legacy `UpgradeToneMap` when viable.
- If the vanilla LUT path hard-clips or log-shapes into SDR, do not accept `saturate(untonemapped)` as `neutral_sdr`; use a safe LUT-domain proxy/reconstruction path, or a three-argument `ToneMapPass` only when `neutral_sdr` is an engineered/proven reference baseline that matches the grade path.
- Do not rely on hard clip alone when it damages hue/saturation before a LUT; use max-channel/N2 plus gamut compression/reconstruction where appropriate, or selectively emulate vanilla hue/saturation clip effects when those effects are intentional.
- Use `ToneMapPass` with tone map type Vanilla/0 when the game's vanilla process should remain the tonemap and RenoDX only supplies optional user grading; provide a Preset Off or equivalent reset that disables custom grading/effects and returns as close to true vanilla as resource upgrades allow.
- Keep explicit RGBA8U/UNORM clamp emulation scoped to Vanilla/0 or Preset Off preservation paths; do not reuse that clipped value as `neutral_sdr`, a LUT proxy, or a non-vanilla HDR bridge.
- For SDR LUTs, compress the proven HDR/reference signal into a neutral SDR/LUT-domain proxy, sample the vanilla LUT in its real domain, usually sRGB/gamma, preserve masks/strength/scaling, decode to linear when needed, then reconstruct or feed a graded `ToneMapPass` path.
- Preserve LUT centering/addressing as sampling fidelity, but review grading and HDR bridge correctness separately.
- Decode encoded/gamma values before `ToneMapPass`, PsychoV, or any tonemapper; encode only for a proven encoded LUT domain or output path.
- For modern PsychoV paths on LUT-heavy games, follow the Starfield/Wobbly Life shape: compute the PsychoV HDR result, compress it into neutral SDR/LUT space with max-channel and/or gamut compression, apply the vanilla LUT/effects, then reconstruct HDR/reference range before final output.
- When referencing another mod, point to the specific pattern being recommended, such as a max-channel/gamut-compressed LUT bridge or selective clip-emulation path, and explain why that pattern fits this PR. Do not ask authors to copy a mod wholesale.
- Prefer `renodx::lut::Config` with explicit `type_input`, `type_output`, size/precompute, strength/scaling, and sampling selection; use direct texture sampling only when matching a proven vanilla packed/offset path.
- For simple games without meaningful LUT/effect complexity, a straightforward graded `ToneMapPass` path can still be the right answer.
- Move final scRGB/PQ/HDR10 conversion to a thin proxy/output shader using `renodx::draw::SwapChainPass(...)` only after source/resource proof.
- Prefer HDR10/PQ output with an SDR/HDR toggle using the swapchain-resource-analysis output preset synchronization pattern. Keep scRGB available only for rare cases that need it, such as a specific integration or compatibility requirement.
- Keep creative controls default-neutral and expose non-neutral looks as sliders or presets rather than baseline behavior.
- Keep mod PRs focused on the relevant game/mod plus required shared support. Ask to split unrelated core, CI, vendor, cleanup, or other-game changes into separate PRs, and keep commits tidy enough that each commit has a clear purpose.
- Configure `shared.h` explicitly with `RENODX_RENO_DRT_TONE_MAP_METHOD` set to `NEUTWO` (or an explicit PsychoV version plus `peak_before_gamma` when output gamma correction is enabled), `RENODX_TONE_MAP_CLAMP_PEAK = -1.f`, and `RENODX_GAMMA_CORRECTION` gated off for SDR output and Preset Off (see `.agents/skills/handle-sdr-tonemap-lut/SKILL.md`).
- Reuse `renodx::draw`, `renodx::tonemap`, `renodx::color`, and `renodx::lut` from `src/shaders/`, prefer `*Safe` math helpers, and guard negative luminance/channels before gamut compression; factor reused game-specific logic into local `.hlsli` includes.
- Narrow `resource_upgrade_infos` to proven formats, usages, and size/aspect-ratio constraints; prefer `shared.h` macros consistently in shaders rather than scattered direct `shader_injection.*` reads.
- On native-HDR mods, review the game's native HDR10/scRGB pipeline directly (mark proxy-only checks `N/A`), gate HDR sliders on `swapchain_is_hdr`, and protect UI/scene brightness separation.
- Keep UI labels/tooltips concise and user-facing, use `Game Brightness`/`UI Brightness` (never `Paper White`), follow `color-science-terminology.instructions.md`, update `metadata.json`, and remove `.dev/` dumps, `.cso` binaries, and game-local test harnesses from mod PRs.
- Summarize runtime verification honestly per `docs/MAKING_MODS.md` (shader hashes, resource/output evidence, Lilium checks, and remaining unverified scenes/configurations).
