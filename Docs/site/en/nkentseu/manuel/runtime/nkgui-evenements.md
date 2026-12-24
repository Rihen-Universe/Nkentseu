---
titre: NKGui: the events of a document and their listeners
resume: A .nkgui behavior can fire on an event (Click, Changed, Hover…) instead of running on every frame. The listener table exposes to the C++ the events a widget receives, routed by identifier, with a structured and named payload.
ordre: 69
versions: dev
cles: nkgui event behavior click changed hover doubleclick focus keydown wheel submit drag drop listener routing identifier viewport
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## When a `behavior` fires

At first, the language did not say **when** a `behavior` runs: the host ran them all, once per frame. A costly
consequence: every call had to be idempotent. A `Callback` that toggles a state became a 60 Hz blinker, and a
component could not **answer**, only **be in a state**. Rodolf, on September 26th, 2026: "think of wiring them", and
"if you judge that other events should be added, even not used yet but with a defined use, then add them".

### The syntax invents nothing

```text
behavior "boucle"           { ... }   <- every frame, as before
behavior "boucle"(Changed)  { ... }   <- only when the value changes
behavior "sauver"(Click)    { ... }   <- only on click
```

The parenthesis takes the same place as in `appearance(Hover)`, which the archive already reads. No grammar to add,
no reader to touch. And it is **strictly additive**: a `behavior` without a parenthesis behaves exactly as before, run
on every frame, so existing documents run unchanged.

Another spelling is planned, `on Changed(value) -> Behavior "..."`, which would also carry the parameters of the
event. It is not implemented, and that is not an oversight: none of the twelve events carries a parameter yet. The
parenthesis says **when**; the day it is needed to say **with what**, `on` will be added next to it.

### The twelve events

The first three are **fired** today (`NkGuiEvenementADesSources`):

| Event | What it is for |
| --- | --- |
| `Click` | the basic gesture, detected where the host already fires the action |
| `Changed` | a bound value changed since the previous frame; it is what lifts the idempotence obligation |
| `Hover` | the pointer is over the widget (a preview that starts on hover) |

The nine others are **recognised**, written, validated and counted (`evenementsSansSource`), but not yet fired for a
`behavior`. A document that uses them states its intention, and the counter says it is not served yet:

| Event | What it will be for |
| --- | --- |
| `DoubleClick` | renaming in a list, opening an item |
| `ContextMenu` | the right click (the `ContextMenu` role is not mounted yet: both gaps will close together) |
| `Focus`, `Blur` | knowing which field the user edits, and validating on leaving it |
| `KeyDown` | the shortcuts specific to a component, active only when it has the focus |
| `Wheel` | the zoom of a view, the scrolling of a track |
| `Submit` | Enter in a field: one asks to **act**, `Changed` to **follow** |
| `DragStart`, `Drop` | taking an item from a library, dropping it elsewhere |

## Listeners: the events towards the C++

Rodolf, on September 27th, about the infinite canvas: "this panel must receive the keyboard and mouse events […] and
if it receives them the C++ code must listen to them". Then: "each panel widget and others exposes its events when it
receives them […] since we could have several viewports in an application".

`NkGuiEcouteurs.h` is that table: a widget that receives an event exposes it to the C++, **routed by identifier**. No
"picking" hook (where did I click?): the application already knows its geometry, it only needs the events. Three
viewports in a window are three identifiers, with nothing special to plan.

### Not a second vocabulary

The table invents no name: it reuses the `NkGuiEvenement` enumeration. It is the **missing source** for the nine
recognised events, on the C++ side. Each time a source is added for the `behavior`, `NkGuiEvenementADesSources()` must
admit it: declaring is not delivering, and letting it lie would make believe delivered what is only recognised.

### Why not the callback table

1. **The direction is reversed**: a `Callback` goes from the document to the application; an event comes from the
   input and must find the widget under the pointer, or the one that has the focus.
2. **The payload is structured**: an event carries a position in two frames, three buttons, three modifiers, one key,
   two wheels, not four anonymous values.
3. **And that is what decides**: an application that read the Y coordinate in `args[2]` would become wrong, with
   nothing shouting, the day a field is added in the middle. A named structure (`NkGuiEvtDetail`) does not shift.

The **shape**, though, is that of the [callbacks](@/manuel/runtime/nkgui-rappels): a `name -> function` table, a cap,
and the counters (wired, replaced, refused, served, without a recipient).

`NkGuiEvtDetail` only grows **at the end**: it will end up initialised by position somewhere, and a field slipped in
the middle would shift everything after it without a compile error when the types agree.
