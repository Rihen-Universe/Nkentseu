---
titre: NKRenderer: screen-space reflections, on every backend
resume: What NKRenderer's screen-space reflections do (a separate half-resolution pass), how you turn them on, their settings, and what it took to run them on OpenGL, DX11 and DX12 as on Vulkan.
ordre: 50
cles: nkrenderer reflections screen ssr backend vulkan opengl dx11 dx12 metal variables bindings
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What they are for

A waxed floor, a window pane or a metal reflects its surroundings. Probes and the environment map give a blurry,
distant reflection; screen-space reflections add what the camera already sees: the bay window in the parquet, the
cabinet in the tiles. They only see what is on screen: off screen, rendering falls back to the probes.

## How they work

The pass runs once per pixel, at half resolution, after the scene is drawn:

1. `SsrPrep` copies the image and its linear depth; `SsrNiv1` to `SsrNiv3` build a pyramid from it.
2. `SsrTrace` marches the reflected ray through that image (normal and roughness come from a second output of the
   Geometry pass).
3. `SsrResolve` rebuilds the reflection at full size and blends it with its history; `SsrStore` keeps it.
4. On the next frame, the `PBRSsrP` variant of the PBR shader reads that reflection (`Include/NkSsrLire.glsli`): the
   fragment reprojects into the previous image and takes the reflection of the pixel it saw. The cost: one frame of lag.

## Turning them on

On Vulkan and DX11, the configuration is enough (`postProcess.ssr`, set by `ForFilm`, `ForArchviz` and the `NK_ULTRA`
and `NK_CINEMATIC` tiers), or the `NK_SSR=1` variable. DX11 has them by default since 02/12/2026: its reflection
differs from Vulkan's by 1 % of the signal. On OpenGL and DX12 they still only turn on with `NK_SSR=1`: OpenGL becomes
default once its gap falls under 2 % (it is 2.3 % since the foliage fix, 7 % before), DX12 once it is measured. `NK_SSR=0` turns them off everywhere. The
deferred renderer does not have them. Metal is not tested yet: `NkSsrDorsalPossible` refuses it.

An application that does not ask for reflections (PV3DE, for example) does not change: outside Vulkan, the four
reflection textures are only added to the global set when reflections are active (`NkRender3D::DemandeLiaisonsSsr`,
called by `NkRendererImpl` before `NkRender3D::Init`).

## Switching them while running

Normally, reflections are decided when the renderer is created: changing `postProcess.ssr` afterwards does nothing. If
your application wants a checkbox that turns them on and off, create the renderer with
`postProcess.ssrBasculable = true`. A `SetPostConfig` with a different `ssr` then switches them on the next frame
(`FlushGraphRebuilds`, before the scene): the renderer waits for the GPU, sets or removes the `PBRSsrP` variant,
recreates the Geometry pass pipelines and the material pipelines, then rebuilds the graph. The scene (meshes,
materials, textures), the camera and the other settings stay. `RefletsEcranActifs()` tells you right away whether they
will be computed: under OpenGL and DX12, the request alone does not turn them on (`NK_SSR=1` is needed), and your
checkbox can say so.

What the reservation costs: under DX11, the four reflection textures join the global set at creation (under Vulkan,
they are always there). With the box unchecked, the image stays bit-identical to the one before.

In NKCraft, this is the "Reflets d'écran" box of the render settings, below ambient occlusion: unchecked by default,
saved with the scene (the `reflets` object of the `rendu` block; a scene without it has them off). Checking or
unchecking shows a short message; `NK_SSR=1` or `NK_SSR=0` always win over the box.

| Variable | Default | Effect |
| --- | --- | --- |
| `NK_SSR` | (the configuration) | `1` turns them on, `0` off |
| `NK_SSR_EPAISSEUR` | 0.2 | assumed thickness of an object (m) |
| `NK_SSR_DISTANCE` | 30 | maximum ray length (m) |
| `NK_SSR_SONDE` | 0 | `1` shows the reflection alone, `2` its confidence |
| `NK_SSR_POIDS` | 0.2 | weight of the current frame in the history |
| `NK_SSR_SIGNE` | 1 | `-1` flips the screen convention (a test counter-proof, never a setting) |

## Screen orientation

To go from a screen point to its pixel, the shaders receive a sign in `ssrParams.y`:
pixelY = (0.5 - 0.5 x sign x ndc.y) x height. It is +1 on all four backends: on OpenGL too, geometry is flipped when
the shaders are compiled (`flip_vert_y`), so the scene targets have the same orientation as on Vulkan. Only the sky,
drawn by a full-screen pass that is not flipped, uses -1 on OpenGL (`NkRender3D::SigneYEcran()`). The test bench showed
it: with -1 on OpenGL, the reflection alone differed from Vulkan's by 44 % of its signal; with +1, by 7 %.

## Why they only ran on Vulkan

The reflection is read through four textures of the global set, at bindings 32 to 35. Vulkan has real descriptor
sets; the other backends emulate them, and their tables stopped at 32: OpenGL stored bindings by number in a table of
32, DX11 kept 32 entries for a set that has 35, DX12 only declared `t0` to `t31` and `s0` to `s31` in its root
signature. These tables now go up to 40, and a binding beyond is ignored instead of being written out of bounds.

## What the bench measures

The living room of the house (1920 x 1080), 32 accumulated frames, no temporal smoothing:

| Backend | Reflection contrast, without / with | Reflection-alone gap to Vulkan |
| --- | --- | --- |
| Vulkan | 1.248 / 1.471 | (the reference; signal 13.8) |
| OpenGL | 1.246 / 1.469 | 0.31 (2.3 % of the signal; 1.03, i.e. 7 %, before the 02/12 foliage fix) |
| DX11 | 1.253 / 1.457 | 0.15 (1 % of the signal) |
| DX12 | not measured | starts since 02/12 with DXC (see "NKRHI: DX12 and the DXC compiler") |

Without `NK_SSR`, OpenGL and DX11 images are bit-identical to the previous ones; on Vulkan, the image with
reflections too.
