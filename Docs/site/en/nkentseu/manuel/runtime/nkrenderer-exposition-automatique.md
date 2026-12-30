---
titre: NKRenderer: automatic exposure and reproducible captures
resume: How the PP_AutoExposure pass measures the scene and adapts the exposure, its NkPostConfig settings, the start-up read of a black texture, and what a capture needs to give the same image from one run to the next (NK_AUTOEXP_PAS and a fixed frame count).
ordre: 54
cles: nkrenderer nkpostconfig automatic exposure autoexposure luminance adaptation hysteresis tolerance startup capture reproducible bench taa jitter fixed step
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What the pass does

The `PP_AutoExposure` pass (`NKRenderer/Tools/PostProcess/NkPostProcessExposure.cpp`, `RunAutoExposure`) reads 256 points
of the HDR image, weighted towards the centre, and derives the logarithmic mean luminance. It writes it into a 1 x 1
target. Two targets take turns from one frame to the next: one is written, the other is read and holds the previous
frame's value. The value moves towards the measurement the way the eye adapts: each frame it covers the share
`1 - exp(-dt x speed)` of the way. The tone mapping then picks the exposure that brings this mean onto the key
(`autoExposureKey`, middle grey 0.18).

## The settings, in NkPostConfig

| Field | Default | Role |
| --- | --- | --- |
| `autoExposureStrength` | `0` | 0: no automatic exposure; 1: it replaces the user's exposure |
| `autoExposureKey` | `0.18` | the target luminance |
| `autoExposureSpeed` | `2` | the adaptation speed, per second (2: 63 % of the way in half a second) |
| `autoExposureMinLuma`, `autoExposureMaxLuma` | `0.002`, `8` | the bounds of the measured luminance |
| `autoExposureMinExp`, `autoExposureMaxExp` | `0.05`, `40` | the bounds of the resulting exposure |
| `autoExposureToleranceIL`, `autoExposureArretIL` | `0`, `0.05` | the hysteresis: the exposure only moves again when the measurement drifts by more than the tolerance, then goes on until it is within the stop value (in EV). 0: continuous adaptation. Noge sets 0.25 and 0.05 |

The variables `NK_AUTOEXP=<0..1>`, `NK_AUTOEXP_SPEED=<v>` and `NK_AUTOEXP_TOLERANCE=<EV>` remain measuring tools: when
set, they override the configuration.

## The start-up reads a zero

On the very first frame, the target being read has never been rendered: its content is undefined. Since 02/12/2026,
the pass binds the black texture of the resources there. The value read is therefore 0, and the shader recognises the
start-up: it takes the frame's measurement directly. Before, it started from whatever was left in memory. On the
measured renders (NKCraft on four backends, PV3DE, NogeDemo without TAA), the image stays bit-identical. The variable
`NK_AUTOEXP_AMORCAGE_MUTATION=1` restores the old binding: it is the bench's counter-test.

## A reproducible capture

The adaptation follows the real time between two frames. For a game, that is intended. For a bench or a capture, two
runs must nevertheless give the same image. The variable `NK_AUTOEXP_PAS=<seconds>` advances the adaptation by a fixed
step each frame (for example `0.0166667`, one frame at 60 Hz), whatever the real pace. When it is absent, nothing
changes.

This fixed step is necessary, but not always enough. Measurement of 02/12/2026 on `NogeDemo --capture`: even with
`NK_AUTOEXP_PAS`, and even without automatic exposure, the image changes from one run to the next. It falls into a
small family of recurring images. The cause is the TAA jitter: its phase moves by one position each frame, on a cycle
of 8 (`NkRender3D`, Halton sequence). NogeDemo captures after 3 seconds of real time, hence after a number of frames
that varies. With the TAA off (`NK_NOGE_TAA=0`), three runs give the same image, bit for bit. A reproducible capture
with the TAA therefore needs both: capture after a fixed number of frames, and set `NK_AUTOEXP_PAS`.

## In a program

The fields are set in the `NkPostConfig` the application passes to `NkRenderer::SetPostConfig`. Raising
`autoExposureStrength` from 0 to a positive value adds the pass to the graph (the graph is rebuilt on the next frame);
the other fields are read every frame.
