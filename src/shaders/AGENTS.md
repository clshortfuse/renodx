# AGENTS: shared HLSL shaders

Scope: shared HLSL files in `src/shaders/`.

## Design rules

- Treat these files as shared shader library code used by multiple mods.
- Preserve existing function behavior and signatures unless the user explicitly asks for a migration.
- Preserve backwards-compatible defaults for shared macros/configs inherited by existing mods (such as `draw.hlsl` and `reno_drt.hlsl`); expose new tonemapper or pipeline behavior via explicit opt-in configuration or named helpers rather than silently changing existing mod output.
- Keep shared headers compatible across the shader targets that include them (FXC SM4/5, DXC SM6, and SPIR-V/GLSL paths where applicable).
- Guard against NaNs and wide-gamut negative channels/luminance: prefer `*Safe` power/gamma helpers, safe division, and negative-luminance protection before gamut compression.
- Follow `.github/instructions/color-science-terminology.instructions.md` for new identifiers, parameters, and comments (linear relative luminance $Y$ vs. nonlinear luma $Y'$; never call linear RGB residuals `chroma`).
- Avoid changes that increase register pressure or instruction count without a clear benefit.

## HLSL readability

- Follow the root HLSL readability rules instead of restating them here.
- Shared shader helpers must preserve existing signatures and be justified by reuse, a stable shader concept, or real complexity.

## Verification

- Build the smallest relevant game target that consumes the changed shader code.
- If a change affects visual output, document the expected runtime visual difference.