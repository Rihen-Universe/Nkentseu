---
titre: NKVFX: the liveness check, "it runs" and not only "it registers"
resume: NkMeasureLiveness times an opaque tick at two resolutions, alternating, and returns the ratio of the medians. A live system follows its complexity (close to 4 when both sides of a grid are doubled); a system that only registers the parameter stays close to 1.
ordre: 81
versions: dev
cles: nkvfx liveness check tick resolution ratio median stopwatch bench probe declared honoured
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## The home-grown defect, and the only witness that separates it

Several times in this repository, a **declared** parameter was not **honoured**: a registered system that nothing ran,
a written value nobody read. A call counter does not see it: it counts intentions. A single witness separates the two:

> If the time per frame does not move when you double the resolution, the system does not run.

`NkVfxLiveness.h` measures exactly that, for **any** host: the bare producer in a bench, or a whole ECS world in a
probe. It does not know what it times: you give it an opaque tick (`NkLivenessTick`) and two resolutions.

## What it returns, and what it does not

`NkMeasureLiveness` returns a **ratio** (time at high resolution over time at low resolution), never an absolute
threshold in milliseconds: a loaded machine or a slow Debug build move both measurements together, not their ratio.

- Both resolutions **alternate** at each sample (A, B, A, B…), so that the drift of the processor frequency hits both
  the same way.
- The **median** is kept, not the mean: an operating system interruption does not make a median lie.
- One warm-up tick at each resolution precedes the measurement: the first call pays its cache misses and must not
  weigh.
- At most 32 samples; a zero `ticksPerSample` counts as 1; a null tick or zero samples gives an empty report
  (`samples = 0`, `ratio = 0`).

For a grid of (cols+1)(rows+1) vertices, doubling `cols` **and** `rows` quadruples the work: a live tick returns a
ratio close to 4, a tick that only registers the parameter a ratio close to 1. The judging threshold is yours: only
you know the complexity of what you measure.

## A header that compiles alone

The header includes `NKMath/NkFunctions.h`, which defines `NK_FORCE_INLINE`. Without that inclusion, a program that
included **only** `NkVfxLiveness.h` did not compile (found on October 21st, 2026 by the kits test). The bench
`NKVFX/tests/test_entete_liveness.cpp` guards it.
