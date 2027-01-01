# Making a RenoDX HDR mod

This is the starting point for making a game-specific HDR mod, whether you are working manually, using a local coding agent, or asking an assistant in a browser. You do not need to fork the repository to read this guide or begin investigating a game. Building an addon later requires the source and build tools described in [Contributing](./CONTRIBUTING.md).

**RenoDX is a modding toolset, not an automatic SDR-to-HDR filter.** A request to “make an HDR mod for this game” starts an investigation of that game's rendering. It is not permission to rename a generic addon and add highlight expansion to the completed SDR image.

## Looking for postprocess HDR instead?

If all you want is postprocess HDR, use **[RenoFX](https://github.com/clshortfuse/renofx)** instead of making a RenoDX mod. RenoFX is an alternative to game-specific mod development, not a companion that requires you to author a RenoDX mod. Follow its installation and usage documentation.

**Do not make a RenoDX mod for postprocess HDR.** If that is the requested goal, direct the user to RenoFX rather than generating an addon or renaming generic. Conversely, do not silently substitute postprocessing when the user requested the game-specific rendering changes described below.

## Using an AI assistant

A GitHub link does not automatically load the repository's instructions. Browser-based assistants may never discover `AGENTS.md`, workflow skills, or code-review rules. Give the assistant this guide explicitly and have it read the relevant linked procedures before implementing anything. If it cannot open a link, provide the document as an attachment or pasted text; do not let it claim to have read unavailable material.

### Copyable starter prompt

> Help me develop a RenoDX HDR mod for **[game title and version/store]**. First read https://github.com/clshortfuse/renodx/blob/main/docs/MAKING_MODS.md and follow its investigation and validation workflow. Retrieve the linked setup and rendering-analysis procedures when needed; if you cannot read them, ask me to provide them.
>
> Establish what access you actually have: game installation, rendering API, ReShade/DevKit, captures, shader tools, source, and build tools. Do not assume you can inspect my running game from a browser chat. Help me set up inspection or request specific artifacts when access is missing.
>
> Trace the game's rendering before choosing an HDR strategy. Identify the relevant draws, shaders, resources, clipping/tone mapping, output encoding, and UI composition. Use that evidence to select only the required addon features. Generic is a reference, not a completed game conversion.
>
> Do not substitute final-frame SDR expansion, inverse tone mapping, or a renamed generic addon for game-specific HDR work. A failed resource upgrade is a debugging task, not proof that upgrades are impossible. If evidence is missing, identify the blocker and the next concrete capture or test instead of inventing limitations or claiming completion.
>
> Preserve the vanilla appearance by default, validate any decompiled shader baseline before editing it, and test the resulting mod in the game. Retain original decompiled shader bodies with narrow `// CUSTOM:` edits instead of rewriting shaders from scratch, and reuse `src/shaders/` primitives instead of hand-rolling color or tone-map math. Keep an evidence record and distinguish setup, hypotheses, implemented changes, and verified behavior. Compilation or an HDR display signal alone is not completion.

## 1. Establish access before promising an implementation

Record the game version/store, executable, graphics API, architecture, and whether a mod already exists. Establish who can run the game and collect evidence.

| Available access | Useful next step |
|---|---|
| Only a game title, screenshot, or downloaded addon | Establish the environment and arrange inspection. These inputs do not reveal the rendering pipeline. |
| Browser assistant without local tools | Have the user collect specific DevKit captures, shader dumps, and logs. Analyze those artifacts and request the next missing evidence. |
| Local game and DevKit | Capture representative frames and trace draws/resources. Connect MCP if the assistant supports it; otherwise use the DevKit interface and export artifacts. |
| Source and compiler, but no game or captures | Prepare tooling or a clearly labeled scaffold. Do not claim a game-specific HDR implementation has been established or validated. |

Use the [development setup workflow](../.agents/skills/setup-game-mod-dev/SKILL.md), [build instructions](./CONTRIBUTING.md), and [DevKit/MCP guide](./DEVKIT_MCP.md). The workflow documents are ordinary Markdown and can be read without an agent-specific skill loader.

For local inspection, use ReShade with full add-on support and the RenoDX DevKit. Include Lilium's HDR analysis shaders for output checks. A browser assistant has no local game access merely because these tools are installed on the user's machine.

**Checkpoint:** inspection is available, or the missing access and exact artifacts needed are documented. A compiled scaffold establishes setup only.

## 2. Investigate the game before choosing a strategy

Follow [swapchain and resource analysis](../.agents/skills/swapchain-resource-analysis/SKILL.md). Start at presentation as a navigation point, then trace backward through the actual draws and resources.

Identify:

- Final output format, transfer encoding, and swapchain color space.
- Scene rendering/composition, exposure, bloom, tone mapping or hard clipping, color grading, and UI/video composition where present.
- Input/output resources and shader hashes for the relevant passes, including formats, copies, resolves, and blending.
- Where useful range exists or could survive an earlier shader/resource change, and where it is lost.

Use resource contents and shader behavior together. An 8-bit backbuffer does not prove every upstream value is SDR. A floating-point texture does not by itself prove it contains useful HDR. An already-composited HUD in the final image does not prove earlier separation is impossible.

**Checkpoint:** an evidence-backed rendering map and a proposed intervention point. If the only inspected input is the finished SDR frame, continue investigating; do not implement an expansion filter as a substitute.

## 3. Select the smallest evidence-backed implementation

The strategy may require shader replacements, resource upgrades, an output conversion, UI handling, or a combination. Select these from the observed pipeline, not from everything a template happens to offer.

Treat `src/games/generic` as a minimal authoring reference, not a universal toolkit or a completed game conversion. It supplies infrastructure, not knowledge of your game's rendering. Its settings and capabilities are not evidence that a particular game needs them or supports them. Copying it, changing the exported name, and successfully building it does not create a game-specific HDR conversion. Remove unsupported or unused scaffold features rather than exposing controls that do not work.

Distinguish output conversion from scene tone mapping. A proxy calling `renodx::draw::SwapChainPass` handles presentation; it does not connect a scene-mapping interface to the game's upstream signal. The author must integrate scene processing at proven game-specific shader points and supply the correct upstream and SDR reference signals. Shader registration alone does not prove that scene controls have consumers, and compiling an unused mapper interface does not validate its rendered output.

A final fullscreen pass is appropriate for encoding and presenting a preserved signal. It is not a replacement for preserving that signal upstream. Neutral SDR presentation in an HDR output can be a useful setup checkpoint, but it must be described as such, not as recovered scene HDR.

For a proven shader target, follow the [shader-side tone-map/LUT workflow](../.agents/skills/handle-sdr-tonemap-lut/SKILL.md). Retain original decompiled shader bodies with narrow `// CUSTOM:` edits, and reuse `src/shaders/` primitives (`renodx::draw`, `renodx::tonemap`, `renodx::color`, `renodx::lut`) rather than hand-rolling math. Preserve the game's exposure, effects, grading, and intended appearance by default; do not use extra contrast or saturation as evidence of HDR correctness. Prefer HDR10 with an SDR/HDR output toggle; use scRGB only with a demonstrated reason. For games that already output native HDR10/scRGB, hook the native HDR pipeline directly instead of adding an unnecessary `SwapChainPass` proxy or SDR/HDR toggle, while guarding negative luminance/wide-gamut math, UI/scene separation, and HDR-conditional UI controls. Modern RenoDX HDR mods generally use either an **extend** scheme (Neutwo, a `ToneMapPass` option) or a **replace** scheme (PsychoV); configure `shared.h` accordingly as documented in `handle-sdr-tonemap-lut`.

**Checkpoint:** each replacement, upgrade, setting, and output-path choice has a stated purpose supported by the investigation.

## 4. Diagnose failures instead of changing the goal

A black screen after changing a resource format means the attempted configuration failed. It does not establish that the game cannot support resource upgrades.

Investigate the resource/view formats, pipeline render-target compatibility, descriptors, copies/resolves, blending, and replacement coverage relevant to the failure. In D3D12, baked pipeline formats are a compatibility requirement to account for, not a blanket prohibition on upgrades.

Record what changed, what failed, and the evidence for the suspected cause. Revert the failing experiment when appropriate and isolate the next test. If you cannot proceed, report a specific blocker. Do not turn “this attempt failed” into “the game has no HDR information,” “UI separation is impossible,” or “all upgrades are unsupported.”

Adding BT.2446 expansion or another final-SDR inverse-tone-map technique does not resolve the missing game-specific work. Labeling it optional or acknowledging that it invents range does not make it a completed RenoDX HDR conversion.

## 5. Validate before claiming completion

Preserve original shader bytecode and disassembly. Decompiled HLSL is a reconstruction, not authoritative source. Follow the setup workflow's dump/recompile/assembly comparison, then verify the unmodified replacement against the original output before adding custom behavior.

Test the implemented mod in representative gameplay, menus, transitions, effects, and UI/video scenes. Verify the relevant resources retain the intended range, defaults preserve the vanilla appearance, and output encoding agrees with the selected swapchain color space. Test the shipping path without DevKit replacements supplying missing functionality.

These are different results:

| Result | What it proves |
|---|---|
| Addon builds and loads | Build and loading work. |
| Display receives HDR | The output path signals HDR. |
| Highlights look brighter | The image changed; this does not identify where the range came from. |
| Captures demonstrate preserved upstream values and correct output | Evidence for the actual HDR conversion. |
| Representative runtime comparisons pass | Evidence for the tested scenes and configurations, not every untested case. |

Keep an investigation record with shader hashes, resource relationships, original/baseline comparisons, failed experiments, and remaining unknowns. In a source workspace, use `src/games/{mod}/.dev/notes.md` and related artifacts. Without a workspace, keep equivalent exported files and notes that can be handed to another developer. Release documentation should summarize verified behavior and limitations, not speculative explanations.

**Completion means an evidence-backed implementation validated in the game—not merely a DLL, a brighter screenshot, or a checklist marked done.** If runtime validation is unavailable, say that the implementation remains unvalidated and specify the tests still required.

## Further reading

- [Development setup and baseline validation](../.agents/skills/setup-game-mod-dev/SKILL.md)
- [Rendering-path and resource investigation](../.agents/skills/swapchain-resource-analysis/SKILL.md)
- [Shader-side tone mapping and LUT handling](../.agents/skills/handle-sdr-tonemap-lut/SKILL.md)
- [Build environment](./CONTRIBUTING.md)
- [Live DevKit and MCP](./DEVKIT_MCP.md)
- [Mod review checklist](../.github/skills/code-review/SKILL.md)
