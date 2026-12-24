---
titre: NKVFX: the water producer, from a camera to vertices
resume: NkWaterBuildVertices assembles the water surface of one frame (projected grid, swell, disturbance by bodies, per-vertex colour) in the memory you give it. It knows no host, owns no buffer, and refuses a grid with holes rather than delivering half of it.
ordre: 83
versions: dev
cles: nkvfx water projected grid swell gerstner disturbance hull wake foam beer-lambert bottom vertices indices producer host ecs
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it does not know, and that is the condition for sharing

`NkWaterMeshBuilder.h` knows **none** of its hosts: no ECS, no Noge, no application, no scene. It owns no buffer,
creates no mesh, issues no draw call, touches no device. You give it a camera, parameters and memory; it returns
**vertices** and **indices**.

That is what lets several hosts share the same effect files while representing them differently: Noge through its
ECS, NkAnimaEditor live, NKScena the day it exists. A producer that knew its consumer would soon have two, and serve
both badly. And since it takes **nothing**, it is measured without a window, like the geometry it assembles.

### The idiom the ECS adapter will follow

Noge carries two adapter idioms, and the divergence is deliberate:

- `NkParticleSystem` takes a `renderer::NkRenderer*`: no bench can therefore exercise it without a device;
- `NkFluidVolumeSystem`, more recent, takes the **registry** and not the renderer: with the narrowest dependency, the
  bridge is tested without a window.

The water holder will follow the second: it will take a `NkMeshSystem*`, the narrowest thing it needs, and not the
whole renderer. It is written here so that a merge does not make a third idiom for lack of knowing which to follow.

## The course of a call

1. You size your buffers **before** the call, without a device or a camera: `NkWaterVertexCount` and
   `NkWaterIndexCount` only read the grid. `NkWaterBuildIndices` delegates the tiling to NKMath (a second copy would
   diverge one day).
2. `NkWaterBuildVertices` builds the projected grid of **this** frame (keeping it from one frame to the next would make
   the water follow with a lag only seen in motion).
3. For each vertex, `NkWaterEval` moves the point of the rest plane and returns its analytic normal and tangent. It
   returns a height **around zero**: adding `baseY` is the producer's job. Forgetting it would draw the water at
   altitude zero whatever the plane, a defect invisible as long as one only tests with `baseY = 0`.
4. The UVs come from the grid parameters, not from a projection: uniform by construction, and free.
5. Colour comes last, and it is the only thing `shade` touches: position, normal, tangent and UVs depend on no colour
   setting.

## Refusal, rather than a mesh with holes

`NkProjectedGridVertex` refuses the vertices whose ray misses the plane: a real case at the top edge of the screen. Yet
the tiling assumes a **full** grid of (cols+1)(rows+1) vertices; if one is missing, the topology checked by the witness
(each inner edge shared by exactly two triangles) becomes false. Placing a replacement vertex would make zero-area
triangles, silently.

`NkWaterBuildVertices` therefore refuses **as a whole** and returns zero: missing or too small buffer, empty grid,
water out of view, or at least one missing vertex. The `missing` parameter says how many are missing: it is what tells
"nothing to draw" from "the grid has holes", two causes a lone zero would confuse.

`jacobianOut` receives the horizontal Jacobian of each vertex. The height can be read back on the vertex, the Jacobian
cannot: without it, a probe that wants to judge the foam would have to rebuild the swell, that is, measure a second
implementation instead of this one.

## The parameters (`NkWaterMeshParams`)

### Disturbance by bodies

`disturbance` is **borrowed**, never owned: the host holds it, the producer reads it. It is through it that the hollow
of a hull and the wake of a moving body reach the vertices. It is passed to `NkWaterEval`, so the position, the normal
**and** the tangent carry it; recomposing it afterwards would only fix the height.

Its default is `nullptr`, and the contract is "to the bit": `NkWaterEval` touches nothing when the pointer is null
(each contribution is tested `!= 0.f` before being added, because `y + 0.0f` is `+0.0f` when `y` is `-0.0f`). It is
also the **same** disturbance the physics queries: with two disturbances, a body would float next to its own wake.

### Per-vertex colour

`NkWaterShade` and `NkWaterFoam` had lived in NKMath since September 6th, 2026 without a single caller. Calling them
here, per vertex, is the only place where the chain already exists: the producer holds the height, the Jacobian and
the rest plane, and the vertex format already carries a colour. No new shader, no texture.

When `shade` is false (the default), each vertex receives `color`, a constant RGBA8: the `Default3D` format asks for
one. That default is the chosen error direction: a caller written before per-vertex colour (the witnesses, the ECS
probe, `NkWaterSystem`) gets exactly the same result, to the bit. A parameter added without a neutral default would
silently change what witnesses written for something else measure.

When `shade` is true, `NkWaterSurfaceColor` composes the colour of a point: Beer-Lambert over the bottom
(`NkWaterShade`, set by `optics`), **then** the foam that whitens towards `foamColor` (`NkWaterFoam` returns a value
from 0 to 1, turning it into a colour is the consumer's job). The function is exposed so that an instrument can redo
the computation and compare it to what is painted. `NkWaterPackColor` packs for `NkVertexLayout::Default3D`: the low
byte is **red** (the form of `PackRGBA` in `NkMeshSystem.cpp`), not `0xRRGGBBAA`.

### What the producer lacks: the bottom

`NkWaterShade` wants a depth, hence a terrain, and there is none here. The producer sets a **flat bottom** at
`bottomDepth` under the rest plane (3 m by default, the depth `NkWaterSurface.h` already quantifies: "at 3 m, 36 % of
the red and 98.7 % of the blue remain"), with albedo `bottomColor` (light sand: a dark bottom would make Beer-Lambert
indistinguishable from the deep colour). What it makes wrong:

- depth only varies with the swell, never with the relief;
- there is no shoal and no beach: shore foam, the first source of `NkWaterFoam`, will not rise until a real bottom is
  plugged in;
- the steepening of waves near the shore stays out of reach, and `depthOverride` of `NkWaterEval` stays unused.
