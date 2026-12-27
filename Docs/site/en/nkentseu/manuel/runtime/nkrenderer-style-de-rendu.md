---
titre: NKRenderer: the render style (realistic, drawn, custom) and control over the lights
resume: One style per scene. Realistic keeps the ACES film curve, bit for bit. Drawn outputs the scene colour as it is, so a toon palette reaches the screen without being lightened. Custom lets you pick the curve (ACES, neutral, Reinhard, none), the exposure, the contrast and the saturation. A drawn material can keep its exact colours in a realistic scene. Colours and intensities of the sun, the ambient light and each light.
ordre: 54
cles: nkrenderer render style realistic drawn toon cartoon custom tone curve tonemap aces neutral khronos reinhard exposure contrast saturation palette exact colours sun ambient sky ground light colour intensity nkcraft
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Why a style

An image always goes through a **tone curve** before the screen: it brings the scene light (which can be well above 1)
into the 256 levels of a pixel. NKRenderer used one curve for everything, the ACES film curve. It looks good on a
realistic scene, but it **lightens a drawn palette**: the `#8BC53D` leaf of a cartoon tree came out as
`(165, 210, 59)`, paler than its sprite. So you choose the style of your scene.

| Style | What happens to the scene colour |
| --- | --- |
| **Realistic** (the default) | The previous chain, bit for bit: exposure, bloom, SSAO, ACES curve, saturation when grading is on. |
| **Drawn** | It comes out **as it is**, clamped to [0, 1] and encoded in exact sRGB: a toon palette reaches the screen. No curve, exposure, bloom, SSAO, saturation, table, vignette or grain. |
| **Custom** | The curve you pick, your exposure, contrast and saturation; bloom, SSAO, table, vignette and grain as you set them. |

The curves of the Custom style:

- **ACES**: the film curve, contrasted, which gently compresses strong lights.
- **Neutral**: the Khronos "PBR Neutral" curve. Base colours stay untouched up to 0.76, then they are compressed without
  changing hue. Good to show a product or a palette with some strong light.
- **Reinhard**: `x / (1 + x)`, soft, without a toe.
- **None**: the colour clamped to [0, 1]. What you put in the scene is what you see, as long as nothing goes above 1.

**Contrast** works on a log scale around middle grey 0.18, on the luminance, keeping the ratios between channels (a
colour keeps its hue). **Saturation** moves each channel towards or away from the luminance (0: greyscale).

## In C++

```cpp fragment
renderer::NkPostConfig pp = rendu->GetConfig().postProcess;
pp.styleRendu = renderer::NkStyleRendu::NK_StyleRendu_Dessine;      // or _REALISTE, _PERSONNALISE
// for the Custom style:
pp.courbe     = renderer::NkOperateurTons::NK_OperateurTons_Neutre;         // _ACES, _REINHARD, _AUCUNE
pp.exposure   = 1.3f;
pp.contrast   = 1.15f;
pp.saturation = 1.2f;
rendu->SetPostConfig(pp);   // applied on the next frame, without rebuilding the graph
```

Going back to Realistic gives the previous image bit for bit, whatever was set in between: the style only decides the
end of the chain (`pp_tonemap`), it never erases a stored setting.

## Exact colours for one material

In a realistic scene, a drawn character or tree can keep its exact palette:

```cpp fragment
NkMaterial *tree = NkMaterial::Create(materials, NkMaterialType::NK_MaterialType_Toon);
tree->SetToonPalette(thresholds, colours, 4);
tree->SetCouleursExactes(true);   // its flat colours come out as they are, the rest of the image keeps ACES
```

How and why: the toon of this material writes its coverage **plus 1** in the alpha channel of the HDR image; the tone
pass recognises these pixels (alpha above 1.5), outputs them raw, then gives back the original coverage. We did not
"pre-compensate" the colour (apply the inverse of ACES in the material): it would depend on the exposure actually
applied, which auto-exposure computes on the GPU, and bloom or SSAO would still add to it. We did not add a separate
mask either: it would need one more texture in the tone pass, on four back ends. The flag is exact whatever the curve
and costs no render target. Limits: only an **opaque** toon **with a palette**; the ink line of that material still
goes through the curve; with **TAA** the option does not get through (TAA rewrites the alpha of the HDR image): the
Drawn style still works.

## Control over the lights

What exists and works:

| Light | Colour | Intensity | Where |
| --- | --- | --- | --- |
| Each light (`NkLightDesc`) | `color` | `intensity`, and `exposure` (in stops) | NKCraft: the selected light; `temperatureK` gives a black-body colour |
| The sun | that of its directional light | its `intensity` | The **disc** and the physical sky: `NkSkyParams::sunColor`, `sunIntensity` |
| Ambient light | `NkRender3D::SetIBLColor` | `NkRender3D::SetIBLStrength` | NKCraft: Ambient (intensity, colour) |
| Sky and ground of the ambient | top, horizon, ground gradient | | NKCraft: the environment sky (`Demo3DHostSetEnvSky`); the physical sky has its ground (`ground`) |

Beware: the `ambientColor` and `ambientIntensity` fields of `NkSceneContext` are read by nobody; use `SetIBLColor` and
`SetIBLStrength`.

Measured by the `NkRenduDessineProbe` bench (Custom style, no curve, output brought back to linear): a sun of colour
(1; 0.5; 0.25) gives green / red and blue / red ratios of 0.5 and 0.25; an ambient light of (0.3; 0.6; 1) gives the
same ratios on a grey surface; twice the power gives twice the light; light walls (albedo 0.8) send back more light
than dark walls (0.3): 0.0869 against 0.0329; without any light or ambient, the image is black.

Note, PBR material: on screen, its colour comes from the draw call (`NkDrawCall3D::tint`, multiplied by the albedo
texture), its roughness and metalness from `NkDrawCall3D::roughness` and `::metallic`. `SetAlbedo`, `SetRoughness` and
`SetMetallic` on a PBR material only feed the path tracer: setting 0.8 or 0.3 with `SetAlbedo` gives the same image.
The toon material does read its own colour.

What is missing: without a loaded environment the ambient light is **uniform** (one colour, no sky above and ground
below); the style applies to the whole scene, not yet per camera.

## In NKCraft

Properties, **Style de rendu** group: Style (Realistic, Drawn, Custom); in Custom, Curve, Contrast and Saturation. The
exposure is the one of the render group. Colour grading (next group) applies on top.

## What the bench checks

`NkRenduDessineProbe` (no window, DX11 and OpenGL): in Drawn, every colour of the tree palette comes out within 1/255
(measured difference: 0); with `SetCouleursExactes` in a realistic scene, the same, and the rest of the image does not
change by a single bit; going back to Realistic gives the previous image bit for bit; every curve and every Custom
setting follows its formula within 2/255. Counter-checks: `NK_RD2_MUTATION=courbe_ignoree` and `contraste_ignore` turn
the bench red; `NK_RD_MUTATION=sans_exacte` turns the exact colours red, `lumiere_ignoree` the sun colour,
`albedo_par_instance` the light walls.
