---
titre: NKGui: focus navigation and text undo
resume: Drive a NKGui interface with a gamepad, a remote or the arrow keys, without touching the widgets; and undo or redo in a text field (Ctrl+Z, Ctrl+Shift+Z, Ctrl+Y) by snapshots.
ordre: 64
versions: dev
cles: nkgui navigation focus gamepad remote arrows keyboard game menu undo redo text field ctrl+z
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Focus navigation

`NkGuiNavigation.h` lets you move from one control to the next with the d-pad or the stick of a gamepad (or the arrow
keys), activate it with one button and close with another. It is what makes a game menu playable without a mouse or a
finger, with a gamepad or a TV remote.

- **Off by default**: as long as you do not turn it on, no application changes its behaviour.
- **It asks nothing of the widgets**: it reads the record of [introspection](@/manuel/runtime/nkgui-introspection),
  where every control already drops its kind, its identifier and its rectangle. A control that exists is therefore
  navigable, without one more line in the widgets.
- **It acts through the only public channel**, `ctx.input`, like any application: the focused control receives a
  virtual pointer at its centre (so it shows as hovered, with its usual hover rendering), and activation is a full
  click (position, press, release) spread over three frames, because NKGui resolves hovering one frame late
  (`hotIdPrev`).
- **Movement is spatial**: it picks the nearest control in the requested direction (the gap along the axis, plus twice
  the gap across), like console menus.

Once per frame, after the events and **before** `ctx.BeginFrame`:

```cpp fragment
nav.actif = true;                                       // once
NkGuiNavAvancer(ctx, nav, direction, activer, annuler);
ctx.BeginFrame(dt);
// ... your widgets ...
NkGuiNavDessiner(ctx, nav);
ctx.EndFrame();
```

`direction` comes from the d-pad, the stick or the arrows (with the repeat you want); `activer` from the South button,
`annuler` from the East button. When the mouse moves, call `NkGuiNavSourisBougee(nav)`: the mouse takes over again.

## Undo and redo in a field

On November 5th, Rodolf asked that copy, cut, paste, undo and redo work everywhere in NKCode. The two shared fields
(`NkOverlayTextField` of the kit and `InputTextMultiline` of NKGui) copied, cut and pasted, but neither could undo:
Ctrl+Z did nothing there. `NkGuiTextUndo.h` fills that gap.

- Only one field is edited at a time: the history is **unique**, attached to the buffer that has the caret.
- It holds **snapshots** (text and caret), not operations: one snapshot before each group of changes.
- Letters typed in a row make **a single step** as long as typing goes on without a pause or a caret jump; any other
  gesture (paste, cut, delete, replace) is a step of its own.

In the field, when it has the focus and before editing:

```cpp fragment
NkGuiTextUndo &u = NkGuiTextUndoDe();
u.Debut(buf, buf_proprietaire, caret, temps); // takes the "before" photo
// ... the edits ...
u.Fin(buf, caret, frappe);                    // pushes "before" if the text changed
```

On Ctrl+Z, call `u.Annuler(...)`; on Ctrl+Shift+Z or Ctrl+Y, `u.Refaire(...)`. Both give you back the text and the
caret to restore.
