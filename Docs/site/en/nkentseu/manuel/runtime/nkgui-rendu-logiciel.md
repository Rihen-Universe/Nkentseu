---
titre: NKGui: rendering a draw list without a GPU
resume: NkGuiDrawListRaster renders a NkGuiDrawList into RGBA8 pixels on the processor, without a window or a graphics card, with the same clipping and the same blend modes as the OpenGL backend. For benches, probes and PNG export.
ordre: 61
versions: dev
cles: nkgui rasterisation software cpu drawlist pixels rgba8 png export bench probe blend bilinear clip
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Why it exists

NkUIDesign exports a page as PNG (September 5th, 2026). What it exports is what the canvas draws: a `NkGuiDrawList`.
The list belongs to NKGui; what renders it into pixels without a GPU therefore belongs to NKGui too, the layer below,
and not to the application that needed it first.

Before writing it, we measured what existed. NKCanvas does have a software backend and an offscreen target, but its
context initialises on a window (`NkSoftwareContext::Initialize(const NkWindow &, ...)`). Without a window, there was
nothing to reuse. This rasteriser stays small: it does not replace the backend, it renders what a probe or an export
must be able to prove without a screen.

## What it does

- one triangle per triplet of indices, tested by edge functions at the pixel centre, with the top-left rule: a shared
  edge is covered only once, so a semi-transparent quad has no darker diagonal;
- colour and uv interpolated barycentrically; textures sampled bilinearly, edge repeated (the filter the backend sets
  on fonts and images); a one-channel texture reads as an alpha over white;
- clipping per command (`clipRect`), like the backend;
- the six modes of `NkGuiBlend`, with the factors of the OpenGL backend: Screen (ONE, ONE_MINUS_SRC_COLOR), Darken
  (MIN), Lighten (MAX), PlusLighter (ONE, ONE), Multiply (DST_COLOR, ZERO). The Alpha mode is "over" in straight alpha:
  on an opaque destination (a page), it gives the same result as the GPU; on a transparent destination (an exported
  selection), it keeps a correct colour where the GPU formula would darken.

## What it does not do

- no antialiasing of its own edges (the GPU backend does not do any on these lists either);
- no mipmaps;
- textures are referenced, not copied: keep them alive until the end of `Rasteriser`.
