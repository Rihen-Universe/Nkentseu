---
titre: NKGui: asking what is on screen
resume: Introspection records every drawn widget (kind, identifier, rectangle, state), even an invisible one, at no cost when it is off. The tooltip probe walks a virtual mouse and counts the elements that react to hovering and those that have no tooltip.
ordre: 63
versions: dev
cles: nkgui introspection record bench probe tooltips tooltip hover widget rectangle invisible out of view
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Introspection: reading, not acting

`NkGuiIntrospect.h` serves to **read** what the interface has drawn. It changes nothing and does not act: those two
works come later. The full acceptance criterion, written before the code, is in `Kernel/Runtime/NKGui/INTROSPECTION.md`.

It was born from three losses measured in the same week: three steps delivered without anyone seeing the window, a
context menu wired and invisible for a whole round, a submenu never photographed open. Its first client is the bench.

### A recording, not a query

`NkGuiContext::BeginFrame` resets `hotId`, the identifier stack, the popups, the windows, the containers and the draw
lists: **no control tree is kept**. The context does keep state per identifier (open nodes, tabs, scrolls, windows),
but those are values by key, not a hierarchy, and they say nothing of a button or a label. So each widget **drops its
note** as it submits itself, and you read the record after `EndFrame`.

### What separates it from the old NKUIDesign record

The old record published bare rectangles, with three defects:

1. registration was manual at each call: a forgotten control was absent, as if it did not exist. Here, the widget takes
   the note, once for all its callers;
2. what was not visible was not published. Here, a degenerate rectangle or one out of view is recorded **and marked**
   (`NK_GUI_STATE_EMPTY`, `NK_GUI_STATE_OUT_OF_VIEW`): absent and invisible are no longer confused;
3. it lived in a single application. Here, it is the base: NKEditorKit and all applications inherit it.

### Silent by default

When off, it writes no file, no log, and allocates nothing per frame: an instrument that talks all the time ends up
disabled. Two ways to turn it on, none by default:

- `NkGuiIntrospectEnable(ctx, true)` from the code;
- the environment variable `NK_GUI_INTROSPECT=1`, read only once by `NkGuiContext::Init`.

No input injection function is added: a bench that drives the mouse writes into `ctx.input`, the same public field
every application fills from its events.

## The tooltip probe

`NkGuiSondeBulles.h` counts the elements that react to hovering, and those that have **no** tooltip. It lives in the
context, so every application has it, whatever its loop.

### Why in the context

The kit and the applications test their clicks by hand (`in.mouseClicked` and a rectangle): more than 900 sites as of
December 3rd. No common widget knows that a rectangle is clickable. What they all share is the context, which opens
and closes the frame and holds the final draw list. The probe walks a **virtual** mouse there (never the real one: it
writes `input.mousePos`, like a bench) over a grid, and judges each point by what it changes in the frame.

### The criterion, written before the measurement

- A point is **reactive** if the draw list, mouse placed on it, differs from the reference (mouse outside the window)
  in an area that contains the point. That area (the box of the vertices that differ) is the identity of the element:
  all the points of the same button change the same box.
- An element **has a tooltip** if a tooltip (`SetTooltip`) is set on at least half of its points.
- The tooltip is not painted during the probe, otherwise it would change the compared frame: it is read, then removed.

It does not see a clickable element that changes nothing on hover and has no tooltip: that one is counted by eye, on
the photo. A reaction that does not contain the point (a status text that follows the mouse) counts as "at a
distance"; a one-point box centred on it (a drawn brush) "follows the mouse". Neither is an element.

### The variables

None is set by default; without them, each call is only a boolean test.

| Variable | Effect |
| --- | --- |
| `NK_SONDE_BULLES=<record.txt>` | runs the probe and writes the record; at the end, the boxes stay drawn (numbered red = no tooltip, green = with one) |
| `NK_SONDE_BULLES_ATTENTE=<frames>` | frames before the probe (120 by default) |
| `NK_SONDE_BULLES_PAS=<px>` | grid step (8 by default) |
| `NK_SONDE_BULLES_ZONE=x,y,w,h` | only walks the mouse there |
| `NK_SONDE_BULLES_DESSINER=<record>` | no probe: draws the boxes of a record (for the photo of an application that only has `--capture=`) |
