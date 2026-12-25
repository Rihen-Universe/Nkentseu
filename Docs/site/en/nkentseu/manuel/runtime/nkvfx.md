---
titre: NKVFX: the home of effects
resume: NKVFX hosts the effects (water, embers, later splashes, particles, fluids) that must draw and, sooner or later, meet a geometry. Today it only depends on what its files really use: NKRenderer, NKTime and NKVFXCore.
ordre: 80
versions: dev
cles: nkvfx effects vfx water embers lights particles fluids dependencies nkrenderer nkvfxcore liveness
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Why this module exists

An effect needs to **draw** and, sooner or later, to **meet** a geometry: a splash hits a floor, a particle bounces,
water touches a terrain. Yet NKRenderer knows neither NKCollision nor NKPhysics, and those two do not know NKRenderer.
An effect that needs collision therefore had no home. NKVFX is that common roof:
`NKVFX -> {NKRenderer, NKCollision, NKPhysics}` stays acyclic, none of the three goes back up to it.

## What it contains

| Header | Role | Page |
| --- | --- | --- |
| `NkVfxLiveness.h` | the liveness check: does a system really run? | [the liveness check](@/manuel/runtime/nkvfx-controle-de-vie) |
| `NkVfxLumieresEmises.h` | hundreds of 3D embers become a few lights | [emitted lights](@/manuel/runtime/nkvfx-lumieres-emises) |
| `NkWaterMeshBuilder.h` | the water producer: from a camera to vertices and indices | [water](@/manuel/runtime/nkvfx-eau) |

## Honoured dependencies, not declared in advance

The module only declares what its files use: NKRenderer for `NkVertex3D` (the water producer is pure geometry), NKTime
for the stopwatch of the liveness check, and NKVFXCore, the hostless core, since December 10th, 2026 (Rodolf's
decision) for the emitted lights. NKCollision and NKPhysics are **not** declared, and that is not an oversight: a
dependency nobody honours forces every consumer to link for nothing. They will come with the first effect that needs
them.

`NkVfxLumieresEmises.h` includes nothing from NKVFXCore: only its `.cpp` calls the core. A consumer that lists its
include paths by hand (like `Noge.jenga`) therefore has nothing to change.

## What is not here yet

`NKRenderer/Tools/VFX/` already holds effects (`NkSPHSolver`, `NkParticleStore`, `NkSplashEmitter`, `NkVFXSystem`…)
that would belong in NKVFX. They were not migrated, on purpose: moving files under a live work creates merge conflicts.
Their migration is a separate batch, once they are at rest.
