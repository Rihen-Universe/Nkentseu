---
titre: NKRenderer: colour grading, after the render
resume: Exposure, white balance, contrast, saturation and vibrance, lift, gamma and gain, curves and .cube tables, gathered into one law baked into a 3D table, read by the GPU (pp_tonemap) and by the final path tracer. Neutral by default, bit for bit. In NKCraft: the « Etalonnage » group of the Properties, saved with the scene.
ordre: 53
cles: nkrenderer etalonnage colour grading color grading lut cube 3d table exposure white balance temperature tint contrast saturation vibrance lift gamma gain curves nkcraft path tracer pp_tonemap
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is

Grading acts **after the render**, on the finished image: it changes the look without recomputing any light. It holds
what archviz studio tools hold: exposure, white balance (temperature, tint, and per channel gains), contrast,
saturation and vibrance, lift, gamma and gain, a tone curve and one curve per channel, then a `.cube` colour table (the
Adobe and Resolve format).

Everything lives in `NKRenderer/Tools/PostProcess/NkColorGrading.h`: the settings (`NkEtalonnage`), the law
(`NkEtalonnerCouleur`), `.cube` reading (`NkTableCubeLire`), three named presets (`neutre`, `archviz_chaude`,
`crepuscule`) and baking into a table (`NkEtalonnageCuire`).

## One law, two paths

The law applies in this order, to a linear colour taken after tone mapping:

1. exposure (the colour times 2 to the power EV);
2. white balance: temperature (red against blue), tint (green against magenta) and linear gains;
3. contrast, in logarithm around middle grey 0.18;
4. saturation around luminance (Rec. 709), and vibrance, which saturates dull colours more;
5. conversion to displayed values (sRGB), where the next settings act, as in studio tools;
6. lift, gain, then gamma, per channel;
7. the master curve, then each channel curve (monotone Hermite: a rising curve never goes down);
8. the `.cube` table, blended by its strength;
9. back to linear.

This law is **baked** into a 33 x 33 x 33 3D table. Real time reads it on the GPU, in the tone mapping pass
(`pp_tonemap`), where a table was already planned; the final path tracer reads it on the CPU, with the same
interpolation, between tone mapping and image encoding. Both paths therefore apply the same thing.

## Neutral by default, bit for bit

The default values change nothing (`EstNeutre()`), and then **nothing is applied**: no table, no pass setting. A scene
without grading renders the same image as before, bit for bit; the bench checks it on Vulkan, DX11 and OpenGL against
the reference images.

## The table on the GPU

The table is set by `NkPostProcessStack::SetColorGradingLUTReels`, in half floats (RGBA16F): an 8 bit table indexed by a
linear colour lost the shadows. The colour the table reads is linear when the display chain is sRGB, and encoded by the
configured gamma otherwise: `GammaCouleurLUT()` says which. When linear, the table is **indexed by its square root**,
close to the displayed space: nodes spread evenly between shadows and highlights, and the pass knows it from the sign of
its constant (negative `p1.w`). When already encoded, the colour is the index as it is. Baking follows the same rule
(`NkEtalonnageCuire(..., gammaCouleur, indexRacine)`).

{{exemple:Runtime/NKRenderer/etalonnage}}

## In NKCraft

The **« Etalonnage »** group of the scene Properties, below « Reflets d'écran »: a preset, exposure, temperature, tint,
contrast, saturation, vibrance, lift, gamma and gain (a master slider that moves the three channels together, so a
preset's tint stays), the curve (shadows, midtones, highlights), a `.cube` table chosen among the project's (« Actualiser »
rereads the folder) with its strength, and the vignette. Depth haze is the « Brouillard » group.

Grading is saved with the scene (the `etalonnage` object of the render settings), and only when it is not neutral: a
neutral scene keeps the file it had. The `.cube` table is written as a path relative to the project; missing on opening,
the rest of the grading applies and the console says why. It composes with the clay settings (their gains become linear
balance gains).

The clay gains and the finishing warmth (`fin_etalonnage`) have two tables, and the choice is not made yet. By default,
the old one: an 8-bit 16 x 16 x 16 table that applies the gains in sRGB light. With the variable `NK_ARGILE_CHAINE=1`,
the new one: the grading table (RGBA16F, 33 x 33 x 33), which applies the gains in the light of the chain, the one the
tone mapping pass reads (a 2.2 power). We first believed the old table decoded the colour twice; measurement refuted it
on Vulkan, DX11, OpenGL and DX12. Both tables give the same warmth on the four backends and differ by 3 levels out of
255 at most. The old one stays the default so that existing renders do not change; `NK_ARGILE_MUTATION=1` forces it too.

For benches, the `NK_ETALONNAGE` variable wins over the scene: `identite` sets a table that changes nothing (to measure
the table itself), a preset name sets that preset.

## Grain and sharpening

Two settings of the same "Etalonnage" group, from 0 to 1, off by default (the render then stays bit-exact), saved with
the scene (keys `grain` and `nettete` of the "etalonnage" object).

- **Grain** (`NkPostConfig::filmGrain` and `filmGrainStr`): after the colour table, each pixel is multiplied by
  `1 + 0.25 × strength × n × (1 - l)`, where `n` is a fixed per-pixel noise, triangular in ]-1, 1[ (two draws of Dave
  Hoskins' sine-free hash), and `l` the luminance. There is less grain in the highlights, and black stays black. The
  same law runs on the CPU (`NkGrainFilm`) for the final path tracer image. The grain is fixed: it does not change from
  one frame to the next (a capture stays reproducible).
- **Sharpening** (`NkPostConfig::nettete`): the law of E1's output sharpening (contrast-adaptive, like AMD's CAS: a
  negative lobe on the four neighbours, weaker near black and white, and the result clamped to the neighbourhood's
  minimum and maximum, so no halo and no ringing), applied in the tone mapping pass right after ACES. It does not run
  under local exposure, and the final path tracer image does not get it.

```cpp fragment
renderer::NkPostConfig pp = renderer->GetConfig().postProcess;
pp.filmGrain = true;
pp.filmGrainStr = 0.3f; // grain
pp.nettete = 0.5f;      // sharpening
renderer->SetPostConfig(pp);
```

For benches, `NK_GRAIN` and `NK_NETTETE` (0 to 1) win over the scene in NKCraft.
