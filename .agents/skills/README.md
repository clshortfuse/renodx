# RenoDX Workflow Skills

This folder contains project-local workflow skills for AI agents and contributors. Skills are on-demand procedures: use them when a task matches their domain instead of putting every workflow detail in always-on instructions.

RenoDX keeps shared workflow skills under `.agents/skills/` for the tool-neutral Agent Skills convention.

Default RenoDX mod behavior should be neutral: preserve the vanilla/original SDR art direction and extend its proven pipeline limits into HDR. Default settings should match the original look as closely as practical; visual augmentation belongs in explicit sliders or presets such as `HDR Look`, not in the baseline. Do not assume HDR means more contrast, more saturation, or a new look.

## How to use

- Agents: match the request to the table below, read the relevant `SKILL.md`, then follow its boundaries and handoffs.
- Users: mention the skill name or trigger terms in chat when you want a specific RenoDX workflow.
- Keep `AGENTS.md` for always-on repository rules; keep skills for specialized multi-step work.

## Skill index

| Skill | Use when | Handoff boundary |
|---|---|---|
| `review-code` | Reviewing code or completing C++ changes; auditing DRY, readability, helper callers, failure paths, lifecycle, and style compliance. | Owns review evidence; use the PR/domain skill for domain checks and `graphics-runtime-testing` for behavioral proof. |
| `streamline` | Adding DLAA and DLSS Frame Generation, verifying latest SDK/development DLL deployment, using built-in Streamline/NGX visualizers (`Ctrl+Shift+V`/`Ctrl+Shift+Insert`), validating UI alpha, shared DLSS diagnostics/settings, discovering temporal inputs, tracing camera/jitter/depth/motion, fixing paused FG/optional-pass failures, or building shared capture adapters. | Uses managed bin setup for SDK/runtime provisioning; owns automatic backend prerequisites, built-in vendor visualizers, shared diagnostics/settings/retained suspension, and agent-driven discovery through staged DLAA/FG acceptance. |
| `setup-game-mod-dev` | Starting or resuming a game mod, selecting minimal scaffold capabilities instead of copying generic wholesale, installing ReShade, setting up DevKit, or creating baseline verification. | Owns the scaffold capability inventory used by PR review; hand off to `swapchain-resource-analysis` for resource/output proof and to `handle-sdr-tonemap-lut` for proven shader math. |
| `swapchain-resource-analysis` | Tracing final output, swapchain formats, render resources, `SwapChainPass`, proxy resources, SDR/HDR toggles, or proving whether scene HDR data still exists. | Hand off to `setup-game-mod-dev` for addon wiring/builds and to `handle-sdr-tonemap-lut` after the shader-side target signal is proven. |
| `handle-sdr-tonemap-lut` | Editing shader-side tonemap, hard clip, LUT/color grade, RenoDRT, vanilla/0 `ToneMapPass`, Preset Off vanilla reset, PsychoV gamma/encoding order, gamut compression, hue/saturation clip emulation, or HDR bridge logic after upstream signals are known. | Hand off to `swapchain-resource-analysis` if the target pass/resource or source signal is not proven. |
| `analysis-graphing` | Creating dark-theme plots, curve comparisons, hue sweeps, gamut comparisons, LUT statistics, or image diagnostic panels. | Hand off to `hdr-test-pattern-generation` for source pattern generation and to `bt2020-png-generation` for final HDR PNG output. |
| `hdr-test-pattern-generation` | Generating deterministic SDR/HDR ramps, charts, sweeps, color bars, checkerboards, gamut stress images, or validation sources. | Hand off to `analysis-graphing` for plotting results and to `bt2020-png-generation` for PQ PNG encoding/signaling. |
| `bt2020-png-generation` | Producing or validating BT.2020/BT.2100 PQ PNGs, cICP chunks, ICC/cicpTag behavior, or HDR PNG artifacts from analysis data. | Hand off to `hdr-test-pattern-generation` for synthetic sources and to `analysis-graphing` for plots. |
| `graphics-runtime-testing` | Creating or reviewing proper E2E graphics regression tests with real D3D9, D3D10, D3D11, D3D12, OpenGL, or Vulkan applications, ReShade callbacks, GPU readback, and backend stress coverage. | Hand off to game-specific manual validation only after deterministic native API coverage passes. |

## Maintenance notes

- The `description` field in each `SKILL.md` is the discovery surface. Put important trigger phrases there.
- Skill folders may include referenced templates, snippets, scripts, and resources; link them from `SKILL.md` so agents can load them when needed.
- Keep overlapping skills connected by explicit handoff text instead of copying the same procedure into multiple files.
- Keep examples tied to stable RenoDX concepts or committed project patterns.
- Validate changed Markdown files before committing.
