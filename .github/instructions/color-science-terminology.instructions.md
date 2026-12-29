---
description: "Use when analyzing, discussing, naming, documenting, reviewing, or editing color science, HDR/SDR, RGB, sRGB, HSL, HSV, HSB, transfer functions, luminance, luma, YCbCr, chroma, chrominance, saturation, brightness, lightness, gamut, or color-space math."
---

# Color Science Terminology Fact Sheet

Use this as the terminology authority for agent-generated code, comments, documentation, analysis, and reviews. Do not copy common but incorrect image-processing terminology.

## Classify the signal before naming it

Establish these properties before assigning a color-science term:

1. **Transfer state**: linear-light or transfer-encoded/nonlinear.
2. **Reference**: scene-referred, display-referred, absolute, or relative.
3. **Color space**: primaries, white point, transfer function, and matrix/range where applicable.
4. **Operation**: weighted sum, color difference, opponent-space radius, ratio, or perceptual correlate.

If any property is unknown, use a literal description such as `weighted_rgb`, `rgb_residual`, or `channel_range`; do not guess `luma`, `luminance`, or `chroma` from a variable name.

## Essential distinctions

| Term | Correct meaning | Do not use it for |
|---|---|---|
| **Luminance** $L_v$ | A linear-light photometric quantity, normally measured in $\mathrm{cd/m^2}$ (nits). | Transfer-encoded RGB or a generic grayscale value. |
| **Relative luminance** $Y$ | CIE $Y$ or an equivalent weighted sum of **linear-light** RGB, normalized to a reference white. Coefficients must match the RGB primaries and white point. | A weighted sum of $R'G'B'$ code values. |
| **Luma** $Y'$ | A weighted sum of **nonlinear/transfer-encoded** $R'G'B'$. The prime marks the nonlinear domain. | Linear RGB, CIE $Y$, physical luminance, or scene-linear brightness. |
| **Video chroma / color difference** | Components such as $C_B$ and $C_R$ derived from nonlinear $B'-Y'$ and $R'-Y'$ with standard-specific scaling and offsets. This is one video representation of chrominance, not the definition of chrominance in every color model. | Linear `RGB - Y`, an opponent-space radius, channel range, or a generic saturation metric. |
| **Chrominance** | The chromatic part of a color representation after separating its achromatic coordinate. Its meaning is model-specific: it may be a chromatic-plane vector such as OKLab $(a,b)$ or ICtCp $(C_T,C_P)$, or the magnitude of that vector when hue direction is retained separately. | A term restricted to $Y'C_BC_R$, an unqualified arbitrary RGB residual, or a synonym for saturation. |
| **Model-specific chroma / chrominance magnitude** | The radial magnitude of a named chromatic plane, such as CIELCh $C^*_{ab}=\sqrt{a^{*2}+b^{*2}}$ or OKLCh $C=\sqrt{a^2+b^2}$. It quantifies model-specific chrominance at the accompanying achromatic coordinate. Always qualify the model when context is not already explicit. | Video $C_B/C_R$, a universal cross-model quantity, or every measure of color strength. |
| **Saturation** | Perceptually, colorfulness relative to brightness. A model may also define a coordinate named saturation, whose formula must be qualified, such as `hsv_saturation`; that coordinate is not automatically perceptual saturation. | An unnormalized chrominance magnitude, colorfulness without brightness normalization, or an arbitrary RGB range. |
| **Colorfulness** | Perceived chromatic strength without normalization to brightness. | Saturation or chroma unless the selected appearance model defines that relationship. |
| **Brightness** | A perceptual correlate of how much light appears to come from an area. | Linear $Y$, a code value, exposure, or luminance without an explicitly defined perceptual model. |
| **Lightness** | Brightness relative to a similarly illuminated reference white, such as CIELAB $L^*$. | Luminance, luma, or an arbitrary tone-map output. |
| **Hue** | The attribute represented by angular direction in a defined color model or appearance space. | A raw RGB channel ratio without defining the model. |

## Diffuse white and graphics white

- Use **diffuse white** for the reference-white luminance of image content
  and `diffuse_white_nits` in code when the value is measured in nits.
- Distinguish technical quantities from user-facing control names. Follow
  `src/games/orderofthesinkingstar/addon.cpp`: label the game reference-white
  control **Game Brightness**, not **Diffuse White**. A separately controlled
  UI reference white is labeled **UI Brightness**.
- Do not use **paper white** as a synonym in RenoDX UI, settings, identifiers,
  comments, documentation, or explanations. Existing mods using that term are
  not naming precedents to copy.
- Use **graphics white** for a separately controlled UI/graphics reference
  white. Do not conflate it with diffuse white or display peak luminance.
- For a single SDR-in-HDR control scaling the entire composed image, label it
  **Game Brightness** and describe its technical quantity as **diffuse white**;
  sharing that scale with UI does not require a second control.

## The luma/luminance trap

The coefficients do not determine the term; the transfer state of the inputs does. For BT.709/sRGB primaries:

$$
Y = 0.2126R + 0.7152G + 0.0722B
$$

when $R$, $G$, and $B$ are linear-light values. This is **relative luminance**.

$$
Y' = 0.2126R' + 0.7152G' + 0.0722B'
$$

when $R'$, $G'$, and $B'$ are nonlinear encoded values. This is **luma**.

Therefore:

- Never call `dot(linear_rgb, coefficients)` luma.
- Never call `dot(encoded_rgb, coefficients)` luminance.
- Do not call luma "gamma-corrected luminance"; it is a distinct nonlinear signal component.
- A prime means nonlinear/transfer-encoded, not necessarily a simple power-law gamma.
- Coefficients are color-space-specific. Do not use BT.709 coefficients for BT.2020, AP0, AP1, or another RGB space without an explicit reason.

## Chroma, chrominance, colorfulness, and saturation

These terms are related, but their precise meanings depend on the named color
model or perceptual definition.

- **Chrominance is not limited to video chroma.** Broadly, it is the chromatic
  information represented separately from an achromatic coordinate. The
  representation may retain two chromatic axes, or it may use a magnitude and
  a separate hue angle.
- In cylindrical opponent spaces, the radial coordinate is conventionally
  named **chroma**. CIELCh uses $C^*_{ab}=\sqrt{a^{*2}+b^{*2}}$ and OKLCh uses
  $C=\sqrt{a^2+b^2}$. These are model-specific chroma coordinates and scalar
  chrominance magnitudes; neither is a $Y'C_BC_R$ color-difference signal.
- RenoDX's `colorcorrect.hlsl` uses **chrominance** operationally in this
  model-specific sense:
  - `ChrominanceOKLab` uses `length(oklab.yz)`, scales the OKLab $(a,b)$
    magnitude, and retains the original hue direction and $L$ coordinate;
  - `ChrominanceICtCp` uses `length(ictcp.yz)`, scales the $(C_T,C_P)$
    magnitude, and retains the original hue direction and $I$ coordinate;
  - `ChrominancedtUCS` transfers the model's $C$ coordinate while retaining
    the original $J$ and hue $h$.
  Adaptive MacLeod–Boynton distance from the adapted neutral is likewise a
  model-specific chrominance magnitude when that meaning is declared.
- A scalar chrominance magnitude does not contain hue by itself. An operation
  can nevertheless preserve hue by scaling the original chromatic-plane
  vector or retaining a separate hue coordinate, as the RenoDX functions do.
- $C_B$ and $C_R$ are formed from nonlinear, transfer-encoded components.
  Digital component video is normally **$Y'C_BC_R$**, often written `YCbCr`
  with the prime implied by convention. The $(C_B,C_R)$ pair is a video
  color-difference representation of chrominance, not the universal meaning
  of chrominance or chroma.
- `YUV` properly names an analog PAL-family representation. Do not use `YUV` as the generic name for digital `YCbCr` unless an API or source uses that legacy label.
- `linear_rgb - Y`, `B - Y`, `R - Y`, Euclidean distance from a linear achromatic axis, `max(rgb) - min(rgb)`, and similar quantities are **not video chroma**.
- Name an unnormalized linear difference `rgb_residual`, `opponent_residual`,
  `channel_range`, or a formula-specific distance unless it is explicitly a
  chromatic coordinate of a named model.
- Name a luminance-normalized linear difference a `saturation` or `saturation_metric` only after documenting the exact formula and zero/negative-luminance behavior.
- In CIE perceptual terminology, **colorfulness** is perceived chromatic
  strength, **chroma** is colorfulness judged relative to the brightness of a
  similarly illuminated white area, and **saturation** is colorfulness judged
  relative to the stimulus brightness. Model coordinates are correlates or
  engineering representations of these attributes; their names do not make
  values interchangeable across models.
- HLSL `saturate(x)` means clamp to $[0,1]$. It does not compute color saturation.

## HSL and HSV are RGB engineering models

Do not present HSL, HSV, or HSB as perceptual, colorimetric, device-independent, or physically meaningful color spaces. They are convenience coordinate models built from the minimum and maximum components of an RGB cube. They are useful engineering controls in some applications, but their names do not establish color-science meaning.

- HSL/HSV are **not file or signal formats**. They are piecewise rearrangements of RGB coordinates.
- They inherit the underlying RGB primaries, white point, transfer state, and reference. `HSL` or `HSV` alone is therefore an incomplete signal description.
- Most web and image-editor implementations apply them to nonlinear sRGB code values. A shader may instead apply the same formulas to linear RGB. State which one; the results differ substantially.
- HSL `L = (max(R,G,B) + min(R,G,B)) / 2` is an **HSL lightness coordinate**. It is not CIE lightness, relative luminance, luma, or perceived brightness.
- HSV `V = max(R,G,B)` is an **HSV value coordinate**. Calling it brightness, luminance, intensity, or lightness is misleading even when an API uses the synonym HSB.
- HSL/HSV `S` is an algebraic RGB-cube coordinate. It is not automatically equivalent to CIE/OKLab chroma, a named chrominance magnitude, video chroma, colorfulness, or perceptual saturation.
- HSL/HSV `H` is a channel-sector angle. It is gamut- and encoding-dependent, is unstable or undefined near the achromatic axis, and is not perceptually uniform.
- Equal HSL/HSV coordinate steps do not imply equal visual differences. Holding their `H`, `S`, `L`, or `V` constant does not in general hold perceived hue, saturation, lightness, relative luminance, or colorfulness constant.
- Do not describe HSL/HSV edits as isolating "luminance and chroma," preserving perceptual hue, or operating in a perceptually uniform space.
- Do not use HSL/HSV distances as color-difference metrics or rely on HSL/HSV clipping as a proven gamut-mapping method.

When preserving or documenting an existing HSL/HSV algorithm, use qualified names such as `hsl_lightness`, `hsv_value`, `hsv_saturation`, and `hsv_hue`. Describe the operation as an **RGB engineering transform**, and separately validate any perceptual or luminance-preservation claim.

## Transfer functions and signal domains

- **Linear-light** means values are proportional to light in the declared scene or display reference. It does not by itself mean absolute nits.
- Use **OETF** for scene light to encoded signal, **EOTF** for encoded signal to display light, and **OOTF** for the end-to-end scene-to-display relationship.
- Use `encode` and `decode` when the exact standardized function is clearer than OETF/EOTF language.
- Do not call every transfer function "gamma". sRGB, BT.709, PQ, and HLG are not interchangeable power laws.
- sRGB is a standardized RGB display color space and encoding, not a perceptual color space. Its nonlinear transfer characteristic improves code-value allocation and compatibility with CRT-era display behavior, but does not make RGB or HSL/HSV distances perceptually uniform.
- Do not reduce the sRGB transfer characteristic to "gamma 2.2." It is piecewise, with a linear segment near black and an offset power-function segment using exponent $2.4$ in the encoded-to-linear direction; a simple $2.2$ power is only an approximation sometimes used for discussion or legacy processing.
- PQ code values are nonlinear signal values, not luminance values. They map to absolute display luminance through the PQ EOTF.
- HLG signal values are nonlinear and require the declared HLG system/display context before they can be described as display luminance.
- Scene-linear floating-point RGB is not automatically measured in nits. A declared reference-white or exposure mapping is required.
- scRGB is linear, but its numeric values become absolute display luminance only through a declared scale/reference-white convention.

## Related terms agents commonly collapse

- **Radiance** is a radiometric quantity; **luminance** is its photometrically weighted counterpart. Neither is luma.
- **Luminous intensity** is measured in candela and is not a pixel's luminance. Avoid bare `intensity` unless the formula defines it.
- **Exposure** is multiplicative in a linear domain; one stop is a factor of two. Adding to encoded values is not exposure adjustment.
- **Contrast** is a ratio or relationship between levels, not a synonym for brightness or dynamic range. State whether it is local, global, Michelson, Weber, or a named curve control when relevant.
- **Dynamic range** concerns the ratio between usable luminance levels. **Gamut** concerns the set of representable colors. Wide gamut and HDR are independent properties.
- **Color volume** includes variation across luminance/lightness; a 2D chromaticity triangle alone is not a complete HDR color volume.
- **Tone mapping** maps luminance/dynamic-range relationships. **Gamut mapping** maps colors into a target gamut. A transform may do both, but the terms are not synonyms.
- **Clipping** limits values at a boundary. It is not tone mapping merely because it changes highlights.
- `RGB > 1` means outside a particular normalized RGB cube or reference range. It does not alone prove that the represented color is outside every target gamut or above a known luminance in nits.
- A color space is not specified by primaries alone. Record primaries, white point, transfer function, reference, and signal range/matrix where applicable.
- sRGB and BT.709 share primaries and D65 white, but their transfer specifications and usage contexts differ. Do not treat the names as universally interchangeable.

## Naming examples

| Computation or signal | Preferred name |
|---|---|
| BT.709 coefficients applied to decoded linear RGB | `relative_luminance` or `linear_y` |
| BT.709 coefficients applied to encoded $R'G'B'$ | `luma` or `y_prime` |
| Linear RGB minus linear $Y$ | `rgb_luminance_residual` |
| Length of a linear RGB residual divided by $Y$ | `luminance_normalized_saturation` |
| Encoded, scaled $B'-Y'$ and $R'-Y'$ pair | `video_chroma`, `color_difference`, or `cbcr` |
| $\sqrt{a^{*2}+b^{*2}}$ in CIELAB/CIELCh | `lab_chroma` or `lab_chrominance` |
| $\sqrt{a^2+b^2}$ in OKLab/OKLCh | `oklab_chroma` or `oklab_chrominance` |
| $\sqrt{C_T^2+C_P^2}$ in ICtCp | `ictcp_chrominance` or `ictcp_chroma_magnitude` |
| Adaptive MacLeod–Boynton distance from neutral | `adaptive_mb_chrominance` or `adaptive_mb_radius` |
| `max(rgb) - min(rgb)` | `channel_range` or a named model's saturation metric |
| PQ-encoded channel value | `pq_signal` or `pq_code_value` |
| PQ-decoded absolute output | `display_luminance_nits` when the scale is actually nits |

## Rules for agent output

1. State the transfer domain before interpreting shader math.
2. Use primes in prose and equations for nonlinear components: $R'G'B'$, $Y'$, and $Y'C_BC_R$.
3. Preserve external API names, standardized component names, and decompiled identifiers when changing them would harm traceability. Clarify their actual domain in surrounding prose or comments instead of silently adopting the wrong terminology.
4. Do not mechanically rename existing identifiers across the repository. Apply precise terms to new names and make scoped corrections when semantics are proven.
5. When a formula is only a heuristic, call it a `metric`, `proxy`, `weight`, or literal computation rather than assigning a stronger colorimetric meaning.
6. If the color space, transfer state, or reference is unknown, say so. Ambiguity is preferable to a confidently incorrect term.

## Authoritative references

Prefer primary standards over tutorials, library comments, and widespread image-processing shorthand:

- CIE S 017/E, *International Lighting Vocabulary*.
- CIE 15, *Colorimetry*.
- ITU-R BT.601, BT.709, and BT.2020 for video signal definitions and matrix coefficients.
- ITU-R BT.2100 for PQ, HLG, and HDR television signal representations.
- IEC 61966-2-1 for sRGB.

When a named standard defines a component differently from a generic convention, use the standard's exact notation and definition.
