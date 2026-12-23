# Temporal input manifest: GAME

## Baseline

- Backend/device, executable version, scene, render/output sizes:
- Loaded feature owners and DevKit connection:
- Restart/build authorization:
- Current stage and next agent action:

## Inputs

| Semantic / consumer | Trigger and phase | Source location | Representation / conversion | Frame association and lifetime | Evidence | Status / blocker |
| --- | --- | --- | --- | --- | --- | --- |
| Scene color / DLAA | | | | | | Unknown |
| Depth / DLAA + FG | | | | | | Unknown |
| Motion / DLAA + FG | | | | | | Unknown |
| Camera transforms / temporal processing | | | | | | Unknown |
| Jitter / DLAA + FG | | | | | | Unknown |
| Exposure policy / DLAA | | | | | | Unknown |
| HUD-less color / FG | | | | | | Unknown |
| UI separation / FG | | | | | | Unknown |

GPU location: shader/stage/register/space/subresource or buffer byte range.
CPU location: version-checked module/RVA/field offsets plus capture event.
Evidence: snapshot identity, draw, resource lineage, shader use, and observations.
Distinguish captured, derived, unavailable, and unproven; do not conflate them.

## Agent-owned actions

- Next inspections/tool improvements:
- Required user action (None unless genuinely needed):
- Implementation and validation results:
- Unresolved limitations: