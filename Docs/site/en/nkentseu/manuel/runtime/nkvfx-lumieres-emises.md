---
titre: NKVFX: from 3D embers to the lights of the scene
resume: Hundreds of embers cannot be hundreds of lights. NkVfxLumieresDesBraises groups them on the horizontal plane through the hostless core of NKVFXCore; each group becomes a point light, energy is conserved, and nothing vanishes without being counted.
ordre: 82
versions: dev
cles: nkvfx emitted lights embers grouping cell plane energy conserved report cap nkvfxcore core height
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The problem

A fire throws hundreds of embers; the renderer cannot carry hundreds of lights. Since December 10th, 2026, NKVFX
**groups** them: it is the first use of NKVFXCore by NKVFX.

## How it works

`NkVfxLumieresDesBraises` receives embers (`NkVfxEmission3D`: position, y up, and energy, that is linear colour ×
intensity × alpha) and a cell size.

1. The horizontal plane (x, z) of the scene becomes the plane (x, y) of the hostless core:
   `vfx::NkVfxRegrouperEmissions`, the same computation as the light 2D drawing, groups the embers by square cells of
   `cellule`.
2. Each group becomes **one** point light (`NkVfxLumiere3D`), at the energy barycentre of its embers on the plane, with
   the sum of their energy and their count (`nb`, merges included).
3. When the light cap bites, energy is **conserved**: the core pours a dropped group into the nearest kept one.

Lights come out sorted by cell (z then x). The function returns their count.

## The height

All the lights of one call take the **same** height: the mean of the ember heights, weighted by their energy. One
call is one emitter, one fire: its embers are at about the same level. An ember without energy (or with a NaN
energy), or with a NaN height, does not enter that mean, as it does not enter the groups. Height **per group** will
come with the 3D of the core: it is not an oversight, it is a named limit.

## Nothing vanishes without being counted

The computation is deterministic and allocates nothing: at most `NK_VFX_BRAISES_3D_MAX` (1,024) embers read per call,
the conversion buffer fitting on the stack, and at most `NK_VFX_LUMIERES_3D_MAX` (64) lights returned. The report
(`NkVfxBilanLumieres3D`) counts everything:

| Field | What it counts |
| --- | --- |
| `braises` | the embers kept by the core (energy > 0) |
| `refusees` | the embers beyond `NK_VFX_BRAISES_3D_MAX`, not read |
| `lumieres` | the lights returned |
| `fusionnees` | the groups dropped by the cap, poured into the nearest kept one |
| `debordees` | the embers that fell outside the work of the core (too many cells) |

## The bench

`NKVFX/tests/test_lumieres_emises.cpp` (criteria L1 to L4). Two counter-tests live in the `.cpp`, through the
`NK_WS_MUTATION` variable of all benches: `vfx-lumieres-axes` swaps x and z on output (L2 must turn red);
`vfx-lumieres-hauteur` removes the energy weight from the mean height (L3 must turn red).
