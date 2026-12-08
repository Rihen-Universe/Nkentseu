---
titre: Unkeny: the game interface in detail (reference)
resume: Reference for the game interface: element kinds, anchors and the phone safe area, styles and themes, translations, saved settings, layout per orientation, the .nkgui format and script examples.
ordre: 47
menu: Interface: reference
rubrique: demarrer
cles: unkeny interface ui hud menu pause button text image checkbox slider health bar progress text field list scroll anchor responsive safe area notch portrait landscape focus gamepad keyboard animation fade screen umg canvas
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page de référence créée le 07/12/2026 : reprend sans rien perdre l'ancien texte complet de unkeny-interface (raccourci sur le modèle du guide d'essai). Source : archive unkeny_interface_en_avant.md.
-->

# The game interface in detail

This page is the reference for your game's interface: everything the short page "Your game's interface" does not detail (element kinds, anchors, safe area, styles, themes, translations, saved settings, examples). Read the short page first, then come back here when you need a detail.

![Animation: the HUD (health bar, score) anchored to the screen corners, then the pause menu drawn over the game.](images/unkeny-interface-hud.svg)

## An interface element is an entity

In Unkeny, an interface element (a text, a button, a health bar) is an **entity** carrying the **Interface
element** component (`NkUiElement`). As in Unity: an object, a rectangle, a kind. The tree of your interface is
the scene hierarchy: a button placed under a panel is inside it.

The root of a screen (main menu, HUD, pause) also carries **Interface screen** (`NkUiEcran`). An element that
follows a world object (the health bar above a character) carries **Interface in the world** (`NkUiMonde`).

Because these are described components, you get for free:

- **saving** with the scene and prefabs;
- the editor's **Details** card, field by field;
- reading and writing every field **from a script**, with the same names in all six ways.

## Kinds

The `genre` field says what the element draws and how it responds:

| genre | what it is | its own fields |
|---|---|---|
| 0 panel | a background (or nothing) that holds and arranges its children | `fond`, `bordure`, `arrondi` |
| 1 text | a text | `texte`, `tailleTexte`, `alignTexte`, `couleur` |
| 2 image | a project image, tinted | `image`, `couleur` |
| 3 button | a button; `clics` counts the clicks | `texte`, `action`, `actionCible` |
| 4 checkbox | `valeur` is 0 or 1 | `valeur` |
| 5 slider | a value between two bounds, by steps | `valeur`, `valeurMin`, `valeurMax`, `pas` |
| 6 bar | a progress bar: the health bar; `segments` (n pieces) and `formeBarre` (line or ring, `barShape = ring` in the `.nkgui`) make it a segmented or circular bar that follows its value (a segmented bar lights whole pieces, rounded to the nearest) | `valeur`, `valeurMax`, `couleur`, `segments`, `formeBarre` |
| 7 text field | a field you type into | `texte` |
| 8 list | a scrolling list (wheel, finger) | `defilement` |

## Placing: anchors, pivot, position, size

Each element has two **anchors** (`ancreMin`, `ancreMax`, from 0 to 1 in its parent), a **pivot**, a **position**
and a **size**, in points of the reference resolution. This is Unity's RectTransform and UMG's anchoring:

- merged anchors: the element keeps its size, stuck to that point (a corner, an edge, the center);
- split anchors: it stretches with its parent, and `taille` is what is added.

A parent can also **arrange** its children (`disposition`): in a row, in a column, in a grid, or stacked, with a
gap (`ecart`), padding (`rembourrage`), weights (`poids`, the share of the remaining space), wrapping
(`retourLigne`), and minimum and maximum sizes.

## An interface that adapts to the screen

The screen (`NkUiEcran`) **scales** everything from its reference resolution (`reference`, `adapter`: 0 follows the
width, 1 the height), like Unity's CanvasScaler. It sorts the screen into **classes**: portrait or landscape,
narrow or wide (below or above `rupture` points). Then:

- an element **hides** depending on the class (`masquerSi`);
- a parent **reorganizes**: `dispositionEtroite` replaces its arrangement on a narrow screen. The pause buttons of
  the example are in a row on a computer and in a column on a phone in portrait.

## The safe area

On a phone, the notch, the island, the rounded corners and the navigation bar eat part of the screen. A screen
whose `zoneSure` is true places its root **inside the safe area**: nothing goes under the notch, in both
orientations.

- In the **exported game**, the safe area comes from the real device (NKWindow).
- In the **editor**, it comes from the device simulator of the mobile mode: pick a phone and an orientation, the
  viewport shows the interface as that phone will.
- In the **HUD page**, the Portrait and Landscape screens show the device picked in the **device panel**: the
  "Device: …" button of the **View** bar opens it over the screens, like the "Device:" button of the scene editor.
  On the left, the list of the devices that rotate, by family (phones, then tablets and foldable), each with its
  size, density and system; it scrolls with the mouse wheel or with its scroll bar. A click on a device gives it to
  both screens. On the right, the properties of the picked device: its size in points and in pixels, its density,
  its two orientations, its safe area in portrait and in landscape, what the game receives, its cutout, its corners
  and where these figures come from. A click outside the panel, or Escape, closes it. It is **one device for the
  whole editor**, like Unity's Device Simulator: a device chosen in the HUD page becomes the scene editor's device, and
  the one you choose in the scene, the HUD page shows (when the scene is on Desktop, the page shows the notched phone).
  The safe area is drawn in
  each screen. An element that goes off the
  screen or out of the safe area is announced **in red** to the right of the screen title, with its name
  ("0 hors de l'écran, 1 hors de la zone sûre · hors de la zone sure : Score").

## Several screens

A screen opens and closes through its `ouvert` field. Screens draw by increasing `couche`; the highest respond
first. A **modal** screen blocks the ones below. A screen whose `pauseJeu` is true stops the game while it is open.
A screen whose `fermerSurRetour` is true closes on Escape, the Android back button or the gamepad B button (a
pause): the game does not quit.

## Without scripts: a button's actions

A button can open or close a screen on its own, like a Unity onClick filled in the editor: its `action` field and
the **name** of the target screen in `actionCible`.

| action | what the click does |
|---|---|
| 0 | nothing (a script can react) |
| 1 open | opens the screen `actionCible` |
| 2 close | closes the screen `actionCible` (empty: the button's screen) |
| 3 toggle | opens or closes the screen `actionCible` |
| 4 replace | closes the button's screen, then opens `actionCible` |

## Playing: mouse, finger, keyboard, gamepad

The interface responds to the mouse and the finger (hover, click: press then release on the same element), the
wheel, the arrows and the gamepad D-pad (focus moves to the neighbor in that direction), Enter and A (confirm),
Escape and B (back), backspace and typed text. A script gives focus by writing `veutFocus` to true.

A **list** scrolls with the mouse wheel and **with the finger**, as on a phone. Drag it: it follows the finger. A
finger that moves less than 8 points stays a click on the touched button; beyond that, it is a scroll, and the button
is not clicked. Released while moving, the list keeps its momentum, then slows down and stops by itself. Pulled past
its first or last item, it overscrolls at half speed (a quarter of its height at most), then springs back to the edge
when released. A script places it by writing `defilement` (in points; it is clamped to the end), flings it by writing
`vitesseDefilement` (points per second), and reads `defilementMax`, how much overflows:

```lua
local list = Unkeny.FindByName("Scores")
Unkeny.SetFieldFloat(list, "NkUiElement", "defilement", 0)            -- back to the top
Unkeny.SetFieldFloat(list, "NkUiElement", "vitesseDefilement", 900)   -- fling it towards the end
```

Simple animations start through the `anim` field (1 appear, 2 fade in, 3 fade out, 4 to 7 slides) and last
`animDuree` seconds; `animRelancer` set to true replays it. A finished fade out closes its screen.

## From a script

Everything is read and written through fields, in all six ways, with the same names. In Lua:

```lua
local Hud = Unkeny.Script("Hud")
function Hud:EveryFrame(dt)
  local vie = Unkeny.FindByName("Vie")
  Unkeny.SetFieldFloat(vie, "NkUiElement", "valeur", 35)          -- the health bar follows the hit points
  Unkeny.SetFieldText(Unkeny.FindByName("Score"), "NkUiElement", "texte", "Score : 42")
  local n = Unkeny.GetFieldInt(Unkeny.FindByName("BoutonPause"), "NkUiElement", "clics")
  if n ~= nil and n >= 1 then
    Unkeny.SetFieldBool(Unkeny.FindByName("Pause"), "NkUiEcran", "ouvert", true)
    Unkeny.SetFieldBool(Unkeny.FindByName("Reprendre"), "NkUiElement", "veutFocus", true)
  end
end
```

In Blueprint, these are the **Get Component Field** and **Set Component Field** nodes (Float, Integer, Boolean,
String) with **Find Entity By Name**; in C++, `GetFieldInt`, `SetFieldText`... of the `Unkeny::Script` class; in
Python, C# and AngelScript, the same functions of the `Unkeny` module.

**English names.** Script functions are in English; components and their fields keep their French names in the scene
file and the Details panel. A script may write either: `"UiElement"` means `"NkUiElement"`, `"UiScreen"` means
`"NkUiEcran"`, `"text"` means `"texte"`, `"value"` means `"valeur"`, `"clicks"` means `"clics"`, `"open"` means
`"ouvert"`, `"wantsFocus"` means `"veutFocus"`, and so on for every interface field (the index is kept:
`"points.position[2]"` means `"sommets.position[2]"`). The same example, written in English, plays exactly the same
game:

```lua
Unkeny.SetFieldFloat(vie, "UiElement", "value", 35)
local n = Unkeny.GetFieldInt(Unkeny.FindByName("BoutonPause"), "UiElement", "clicks")
Unkeny.SetFieldBool(Unkeny.FindByName("Pause"), "UiScreen", "open", true)
```

A script can also **react**: `WhenUiClicked(element)`, `WhenUiValueChanged(element, value)`,
`WhenUiHovered(element, entering)`, `WhenUiFocusChanged(element, gained)`, `WhenUiTextSubmitted(element, text)`. An
event goes to the element, then to each of its ancestors: one script placed on the screen (the HUD, the pause menu)
receives the clicks of all its buttons. The exported player and the editor's Play mode deliver them after each
interface frame. They also arrive **while the game is paused** (the P key, or a screen that asks for it): the game
stops moving, but a scripted "Resume" button still gets its click, as in Unity or Unreal.

```lua
local Pause = Unkeny.Script("Pause")             -- placed on the "Pause" screen
function Pause:WhenUiClicked(element)
  if Unkeny.NameIs(element, "Reprendre") then
    Unkeny.SetFieldBool(Unkeny.FindByName("Pause"), "NkUiEcran", "ouvert", false)
  end
end
```

To create an element during play: `UiCreate(parent, kind, name)` and `UiCreateScreen(name)` (Blueprint:
**UI Create**, **UI Create Screen**).

## Styles and themes

A **style** is a named entity that carries the **Interface style** component (`NkUiStyle`): background, hovered
background, pressed background, colour, border, rounding, text size. An element names it in its `style` field (for
example "Danger"). What the style defines wins over the element; what it leaves at 0 (or a negative rounding) stays
with the element. Changing the style changes every element that uses it, in edit mode as in play, and a script can
do it:

```lua
Unkeny.SetFieldInt(Unkeny.FindByName("Danger"), "NkUiStyle", "fond", 817914111)        -- a green, in RGBA
Unkeny.SetFieldText(Unkeny.FindByName("Quitter"), "NkUiElement", "style", "Danger")
```

A **theme** (`NkUiTheme`) goes on the root of a screen: the colours of each kind (background, panel, resting button,
border, text, accent) for the whole screen. A light menu and a dark HUD can live in the same game. Without a theme,
the screen keeps the default colours. Styles and themes are saved with the scene and can be undone (Ctrl+Z).

Styles and themes are driven the same way in all six languages, with the same names. Changing the accent of a
screen's theme:

```lua
Unkeny.SetFieldInt(Unkeny.FindByName("Menu"), "NkUiTheme", "accent", 16711935)          -- Lua
```

```python
Unkeny.SetFieldInt(Unkeny.FindByName("Menu"), "NkUiTheme", "accent", 16711935)          # Python
```

```csharp
Unkeny.SetFieldInt(Unkeny.FindByName("Menu"), "NkUiTheme", "accent", 16711935);         // C#
```

```cpp fragment
Unkeny::SetFieldInt(Unkeny::FindByName("Menu"), "NkUiTheme", "accent", 16711935);       // AngelScript
SetFieldInt(FindByName("Menu"), "NkUiTheme", "accent", 16711935);                       // C++ (Unkeny::Script)
```

In Blueprint: **Find Entity By Name** then **Set Component Field (Integer)**, component `NkUiTheme`, field `accent`.
A colour is written as RGBA in an integer: 16711935 is 0x00FF00FF, an opaque green.

### Nine-slice images and image themes

An image (Image kind) can stretch **without distorting its corners**: `tranche` is the part of the image kept whole at
each corner (0 to 0.5; 0.25 keeps a quarter on each side), `tranchePts` the size of those corners on screen, in points
(16 when not given). Only the middle stretches; a corner larger than the element is reduced to half of it.

A **style** can carry an image: `image` (at rest), `imageSurvol` (hovered), `imagePresse` (pressed), with its own
`tranche` and `tranchePts`. The background of a button, panel, text field, bar or list of that style is then that
image, by state, instead of a flat colour.

A **theme pack** gathers the styles of one skin under a prefix: "Bois.Bouton", "Bois.Panneau", "Pierre.Bouton"... The
`paquet` field of the screen's theme (`NkUiTheme`) says which one applies: an element of style "Bouton" takes
"Bois.Bouton" when the pack is "Bois", and plain "Bouton" when the pack has none. Changing this one field changes the
whole screen at once:

```lua
Unkeny.SetFieldText(Unkeny.FindByName("Menu"), "NkUiTheme", "paquet", "Pierre")
```

### A font per element, its outline and its shadow

Every element that carries a text can **name its font** in the `police` field:

- the name of a font **embedded** in the engine ("Inter", "Roboto", "DroidSans", "DroidSerif", "Karla", "Cousine",
  "SourceCodePro", "DejaVuSansMono", "ProggyClean", "ProggyTiny"): it exists on every platform, phones included, with
  no file to ship;
- otherwise a **.ttf** or **.otf** file of the project, relative to the game folder ("Polices/Titre.ttf"). A name that
  contains ".." or starts with an absolute path is refused: a script reads nothing outside the project.

An empty, unknown or unreadable name breaks nothing: the text takes the default font. A name already tried is never
read again, and at most eight named fonts are kept at once. The layout **measures** each text with its own font: a
text fitted to its width takes the size that ITS font allows, not another one's.

`contourTexte` and `ombreTexte` are two colours (0xRRGGBBAA; 0: none): the outline surrounds every letter, the shadow
sits at the bottom right. A **style** can give all three (`police`, `contourTexte`, `ombreTexte`): what it defines wins
over the element, and the theme pack applies too ("Bois.Titre" can have its own font).

```lua
local titre = Unkeny.FindByName("Titre")
Unkeny.SetFieldText(titre, "NkUiElement", "police", "DroidSerif")
Unkeny.SetFieldInt(titre, "NkUiElement", "contourTexte", 255)       -- opaque black
Unkeny.SetFieldText(Unkeny.FindByName("Gros"), "NkUiStyle", "police", "Karla")
```

The same calls exist in Blueprint, C++, Python, C# and AngelScript, with the same names.

### Translations

A text is translated through a **key**: the `cle` field of an element ("menu.jouer"). Translations live in the game
folder, one file per language, in the NKGui language format: `Langues/fr.lang`, `Langues/en.lang`..., one `key=text`
pair per line; empty lines and lines starting with "#" are ignored.

```
# Langues/en.lang
menu.jouer=Play
menu.quitter=Quit
```

The **scene language** is the `NkUiLangue` component (`langue` field: "fr", "en"...), set on an entity, often the root
of the main menu. Every frame, keyed elements take the text of that language; changing the language (or reloading the
files) shows on the next frame, without restarting. A missing key is shown as is: you see at once what is missing.
This language BELONGS TO THE GAME: the editor's own language does not change.

```lua
Unkeny.SetFieldText(Unkeny.FindByName("Reglages"), "NkUiLangue", "langue", "en")
```

### The exported game takes its languages and fonts along

On export (Build, for Windows as well as Android), cooking copies into the game what its interface reads while
playing: every `Langues/<code>.lang` of the project, and every **file** font named by an element or a style of any
scene of the project ("Polices/Titre.ttf" lands as `Polices/Titre.ttf` in the game). Embedded fonts need no copy. A
font that is named but missing from the project is written to the build Log: the game would draw that text with the
default font, and you know it before shipping.

### Saved settings

A **setting** (volume, quality, player name...) is a named entity carrying the `NkUiReglage` component: its `genre`
(0 real, 1 integer, 2 boolean, 3 text) and its value (`reel`, `entier` or `texte`). A slider, a bar, a checkbox or a
text field **binds** to it through its `reglage` field (the setting's name). The binding works both ways: the player
who moves the slider changes the setting; a script that changes the setting moves the slider. An integer is rounded,
and the slider lands on the kept value.

The exported game reads its settings back at start-up and rewrites them when one changes (once, never every frame):
a `<game name>.reglages` file in the user's data folder, one `name=value` line per setting. A damaged file breaks
nothing: unreadable lines and unknown names are ignored.

```lua
Unkeny.SetFieldText(Unkeny.FindByName("Glissiere"), "NkUiElement", "reglage", "Volume")
Unkeny.SetFieldFloat(Unkeny.FindByName("Volume"), "NkUiReglage", "reel", 0.8)
```

## Portrait and landscape: a layout per orientation

A game can force landscape or portrait (the project's Orientation setting), or let the device rotate. To keep the
interface good-looking both ways, an element can carry the **Layout per orientation** component (`NkUiOrientation`):
one layout in **portrait** and another in **landscape** (anchors, pivot, position, size, visibility, order). When the
screen rotates, the element moves from one to the other:

- in `duree` seconds (0: at once; 10 at most), following `courbe`: 0 linear, 1 smooth (the default), 2 out (starts
  fast, lands softly), 3 in;
- position, size, anchors and pivot slide; the order changes at the start; an element that must appear appears at
  the start, an element that must disappear disappears at the end;
- if the screen turns back mid-transition, the element starts again from where it is.

The element's own fields are always the layout of the orientation **being shown**: moving it (with the mouse in the
viewport, or from a script) writes into that one. Writing the other variant moves nothing until the rotation. So you
lay out your menu in portrait, swap, then lay it out in landscape.

```lua
local carte = Unkeny.FindByName("Carte")
-- in landscape: anchored top right, wider
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysageAncreMin", 1, 0)
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysageAncreMax", 1, 0)
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysagePivot", 1, 0)
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysagePosition", -30, 40)
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysageTaille", 400, 60)
Unkeny.SetFieldFloat(carte, "NkUiOrientation", "duree", 0.25)
Unkeny.SetFieldInt(carte, "NkUiOrientation", "courbe", 2)
```

The same calls exist in Blueprint, C++, Python, C# and AngelScript. A non-finite value written by a script is
replaced by the value being shown; a negative or non-finite duration counts as 0.

## An interface in .nkgui, a project asset

An interface can also be written in a `.nkgui` file, the format of NKGui and of the NKUIDesign mock-up editor: one
role per block (`Button "play" { ... }`), its properties inside. Unkeny reads it with the same reader
(`NkGuiArchive`) and turns it into elements:

- **Roles**: `Panel` (free), `VBox`, `HBox`, `Grid`, `Overlay`, `Text`, `Image`, `Button`, `Checkbox`, `Slider`,
  `Progress`, `TextField`, `ListBox` (and NKGui synonyms: `Column`, `Row`, `Label`, `Switch`...). An unknown role
  becomes a panel that keeps its children; sections that are not elements (`theme`, `behavior`, `appearance`...) are
  counted and set aside.
- **Properties**: `text` (or `label`; `"@t:menu.play"` names a translation key), `size`, `pos`,
  `anchors = (x0, y0, x1, y1)`, `pivot`, `padding`, `gap`, `align = Center`, `color = #F5B83D`, `background`,
  `value`, `min`, `max`, `step`, `checked`, `bind = "Volume"` (a saved setting), `enabled`, `visible`, `action` and
  `target` (what the button does on its own). An unreadable or non-finite value is refused: the element keeps its
  starting value.
- **Reloading** the same file updates the elements of the same name, in place: nothing is doubled, and the game state
  (clicks, focus) stays. A file the reader refuses creates nothing.
- **The project asset**: `NkUiEnregistrerInterface(scene, screen, "Interfaces/Menu.nkgui")` writes the elements of a
  screen (only the values that differ from those of their role), `NkUiChargerInterface(scene, screen, path)` reads
  them back. The file can be read and fixed by hand, and compared line by line.

The compiled example, checked by its bench, is `Engine/Unkeny/exemples/interface_nkgui.cpp` (in the Unkeny
repository):

```cpp fragment
const char *doc = "nkgui 0.4\n"
                  "widgets {\n"
                  "  VBox \"colonne\" {\n"
                  "    gap = 12\n"
                  "    align = Center\n"
                  "    Text \"titre\" { text = \"Pause\"  fontSize = 40 }\n"
                  "    Button \"reprendre\" { text = \"@t:pause.reprendre\" }\n"
                  "    Slider \"volume\" { max = 1  step = 0.1  value = 0.8  bind = \"Volume\" }\n"
                  "  }\n"
                  "}\n";
const ecs::NkEntityId screen = NkUiCreerEcran(*scene, "Pause");
const NkUiStatsNkgui st = NkUiImporterNkgui(*scene, screen, doc, length); // 4 elements created
NkString text;
NkUiExporterNkgui(*scene, screen, text); // the same menu, in .nkgui
```

## In the editor

- The **viewport** shows the interface as the game does **when you play or simulate** (Play, Simulate): on the
  desktop, or inside the screen of the chosen device (phone, tablet, browser...), with its safe area. It never
  overflows that screen, and in Play neither does the game: the device stays whole in the view.
- In **edit mode**, the interface is **not** drawn in the scene view: it has its own editor, the HUD page (and its
  **As in game** button). Its entity stays in the Outliner and in the Details. The **Show interface** toggle, in the
  view bar (and in the Settings menu), shows it anyway; it is off by default and kept for each project
  (`vue.interface=1` in the `.nkprojet`).
- **Add > Game interface** places a screen, or an element (panel, text, image, button, checkbox, slider, progress
  bar, text field, list): inside the selected element if it holds others (a screen, a panel, a list), next to it
  otherwise, and in a new screen if there is none. It gets a free name ("Bouton", "Bouton 2"...) and becomes the
  selection. Ctrl+Z removes it.
- In **edit mode**, with **Show interface**, a click on an interface element **selects** it (its Details open); dragging it **moves** it,
  and Ctrl+Z puts it back (one gesture, one undo). The selected element shows its outline and its two anchors. The
  rest is set in the Details.
- In **play** mode, the interface responds to the viewport mouse; button actions happen.
- **Add > Game interface > Layout per orientation** puts this component on the selected element (both its layouts
  start as the current one; Ctrl+Z removes it). The **Portrait / Landscape** button at the top right of the viewport
  (or **Swap portrait and landscape** in the same menu) rotates the simulated phone; on the desktop it picks the
  first phone of the catalogue. In edit mode the layout changes at once; in play mode the transition is animated.

## The animated HUD: the HUD page

A **HUD asset** is a `.nkgui` file in the Content folder (for example `Contenu/Interfaces/Partie.nkgui`): its elements
(the `widgets` section) and its animations (the `animations` section, which an older reader leaves aside).

- **Create it**: in the Content browser, right-click > **Interface (HUD)…** (or **+ Add** > **Interface (HUD)…**). Give it
  a name ("Partie" is suggested): it is a file, `Contenu/Interfaces/<Name>.nkgui` (the folder is created if missing),
  holding an empty screen, and it opens right away in the HUD page. A name already taken is refused, and the dialog
  says so. In the Details of an entity that carries the **Interface (HUD)** component, **Create…** next to its asset
  does the same and plugs the new interface into the entity (Ctrl+Z unplugs it).
- **Open it**: double-click it in the Content browser. It opens in a "HUD : Partie.nkgui" tab: the hierarchy on the
  left, the properties on the right, and in the middle **three linked screens** sized like the devices (Desktop
  1280 x 720, and the device picked in the "Device: …" panel of **View**, in landscape and in portrait, with its
  safe area;
  at first, the notched phone, 844 x 390 and 390 x 844). Pick an element in
  the hierarchy or in a screen: it is outlined in all three. **As in game** also shows it over the scene view, where
  it cannot be picked.
- **The two timelines**, below the screens. On the left, the list of sequences and animations, and **+ New
  animation**: a keyed animation, a sequence, or from a template (Pulse: the chosen element grows and comes back, in a
  loop; Appear: it fades in).
  - The **sequence timeline** chains animations: each segment is an animation placed on a row. **+ To the sequence**
    appends the chosen animation; the **+** of a row places it at the cursor; drag a segment to move it, drag its edge
    to repeat it.
  - The **key timeline** shows the tracks of the chosen animation. **+ Track** offers, for the chosen element:
    Transform (position, rotation, scale, pivot), Appearance (color, opacity, background, border, shadow), Content
    (text, image, value, font size), Layout (size, padding, gap, visible), and **Any property…** (every described
    field of the element). **◆** keys the element's value at the cursor: change it in the properties, then press ◆.
    A double-click in the timeline adds a key; drag the diamonds; pick the interpolation in the toolbar. Play, loop
    and **Stop**.
  - The **preview** follows the cursor in the three screens; it writes nothing into the asset.
- **Save** (or Ctrl+S) writes the `.nkgui`. The scene entities that show this asset reload it.
- **In the scene**: add the **Interface (HUD)** component to an entity and give it its asset
  (`Contenu/Interfaces/Partie.nkgui`). Its elements appear under it, in the viewport, in Play and Simulate (in edit mode, with **Show
  interface**); they are neither in the
  Outliner nor written into the scene, because they live in the asset (a click on them picks the entity). **Play on
  open** (`aOuverture`) starts `joue` when the scene loads, otherwise the first sequence, otherwise the first
  animation. The player does the same when it loads the scene.
- **From a script**, in the six ways, with the same functions as the rest of the interface. In Lua:

```lua
local score = Unkeny.FindByName("Score")                          -- find an element by its name
Unkeny.SetFieldText(score, "NkUiElement", "texte", "Score : 7")   -- change its text
local t = Unkeny.GetFieldText(score, "NkUiElement", "texte")      -- read it
Unkeny.SetFieldFloat(Unkeny.FindByName("Vie"), "NkUiElement", "valeur", 25)
Unkeny.SetFieldBool(score, "NkUiElement", "visible", false)       -- hide it
local hud = Unkeny.FindByName("HUD")                              -- the entity carrying "Interface (HUD)"
Unkeny.SetFieldText(hud, "NkUiInterfaceHud", "joue", "Pulse")     -- the animation (a sequence: sequence = true)
Unkeny.SetFieldBool(hud, "NkUiInterfaceHud", "relancer", true)    -- start it from the beginning
```

  To stop it: `SetFieldBool(hud, "NkUiInterfaceHud", "enLecture", false)`. You can put **several scripts** on the same
  HUD: a click (`WhenUiClicked`) reaches each of them. The `UnkenyEditor --banc-interface` bench ("Scripts du HUD")
  plays this scenario in Blueprint, C++, Lua, Python, C# and AngelScript and compares the six;
  `UnkenyEditor --banc-page-hud` tests the page, its timelines and the asset in the scene;
  `UnkenyEditor --banc-hud-appareils` runs a HUD on every device that rotates (Android first), in portrait and in
  landscape, by resolution and at physical size, and checks that each corner keeps its margin from the safe area;
  it also tests the device panel (it scrolls, a click changes the screen, the properties are the right ones).

## The engine C++

To build an interface in C++: `NkUiCreerEcran(scene, "HUD")`, `NkUiCreer(scene, parent, genre, nom)`,
`NkUiAncrer(...)`, `NkUiPoserTexte(...)`, `NkUiOuvrirEcran(scene, id, true)`, `NkUiTrouverEcran(scene, nom)`.
The order of a frame: `NkUiAvancer` (animations), `NkDisposerInterface` (where everything goes),
`NkUiInteragir` (inputs), `NkDessinerInterface` (drawing, through NKGui). The complete example (main menu, HUD with
health bar and score, pause) is `NkUiConstruireExemple`, its actions `NkUiExempleActions`.

## Try it

From the `Nkentseu\` folder:

- `UnkenyPlayer --cuire-exemple-interface=FOLDER` bakes a small game with the example;
- `UnkenyPlayer --cuire-exemple-interface-langues=FOLDER` writes a real project (`FOLDER/projet/`: its languages and
  its font) and cooks it like the export into `FOLDER/jeu/`: the example in English, its title in the project font,
  its buttons in DroidSerif; `--jeu=FOLDER/jeu/` plays it;
- `UnkenyPlayer --jeu=FOLDER --taille=540x1170 --marges=64,34,0,0 --zone-sure` plays it like a notched phone in
  portrait; `--ui-pilote=Jouer@10,BoutonPause@30` clicks for you;
- `UnkenyEditor --banc-interface`, `--banc-interface-appareils`, `--banc-interface-viseur`: the benches;
- `UnkenyPlayer --banc-interface-livraison`: a player click reaches the script, in all six ways, pause included.
