---
titre: Unkeny: the game interface (menus, HUD, pause)
resume: Your game's menus, HUD and pause screen, made of entities. Texts, images, buttons, checkboxes, sliders, health bars, text fields, lists; anchors, rows, columns, grids; an interface that adapts to the screen and respects the safe area of phones. Driven without scripts, or in Blueprint, C++, Lua, Python, C# and AngelScript.
ordre: 46
menu: Game interface
rubrique: demarrer
cles: unkeny interface ui hud menu pause button text image checkbox slider health bar progress text field list scroll anchor responsive safe area notch portrait landscape focus gamepad keyboard animation fade screen umg canvas
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page redone on the model of unkeny-guide-essai (07/12/2026) and shortened (492 lines before). The full old text (kinds, anchors, safe area, styles, themes, translations, saved settings, portrait and landscape layout, script examples in the six languages, engine C++) is kept as is in E:\Rihen_Rendus\unkeny_docs_pages_a\unkeny-interface_en_avant.md (and _fr_avant.md). The old animation is removed from the display; its file stays in images/:
- ![Animation: the HUD (health bar, score) anchored to the screen corners, then the pause menu over the game.](images/unkeny-interface-hud.svg)
  Reason: an animated diagram, not the editor; the real captures show the Ajouter menu and the interface setting.
-->

# Your game's interface

This page teaches you to place the HUD (the numbers and bars over the game) and the menus.

In Unkeny, an interface element is an **entity** (an object of the scene). A text, a button or a health bar are interface elements. Each carries the component "Élément d'interface" (interface element).

## Place an element

Click **Ajouter** (Add), in the top bar, then choose "Interface de jeu" (game interface). There you find a screen and the elements: panel, text, image, button, checkbox, slider, progress bar, input field, list.

![The Ajouter menu: the "Interface de jeu" line is boxed, with its 12 choices.](images/unkeny-interface-menu.webp)

The element is placed inside the chosen element if it can hold others, next to it otherwise. It gets a free name, like "Bouton 2". Ctrl+Z removes it.

## See it in the view

By default, the interface is not drawn while editing. Turn on **Afficher l'interface** (Show the interface) in the view bar. You see it, you can pick it with a click, and you can drag it.

![The view bar: the "Afficher l'interface" button is boxed.](images/unkeny-interface-afficher.webp)

Its values are set in the **Détails** (Details, the right panel, which shows the chosen object). When you start with Jouer (Play) or Simuler (Simulate), the interface appears as in the game. The buttons answer to the mouse.

## An animated interface: the HUD page

An animated HUD is a `.nkgui` file in the **Contenu** (Content, the panel of the project's files). To create it, right-click in the Contenu, then "Interface (HUD)…". Give it a name: it opens in the HUD page.

In the middle, three screens show your HUD on the desktop and on a phone, in landscape and in portrait. Below, timelines let you place animations, like a pulse or a fade-in. Ctrl+S saves.

To show it in the scene, add the component "Interface (HUD)" to an entity and give it this file.

## Going further

### Drive the interface from a script

The six ways of writing a script read and change the same fields. In Lua:

```lua
local score = Unkeny.FindByName("Score")
Unkeny.SetFieldText(score, "NkUiElement", "texte", "Score : 7")
Unkeny.SetFieldBool(score, "NkUiElement", "visible", false)
local hud = Unkeny.FindByName("HUD")
Unkeny.SetFieldText(hud, "NkUiInterfaceHud", "joue", "Pulse")
```

### The .nkgui format

It is the format of NKGui and NKUIDesign: one role per block (`Button "jouer" { ... }`) and its properties inside (`text`, `size`, `anchors`, `pivot`, `padding`, `gap`, `bind`, `action`...). Unkeny reads it with `NkGuiArchive`. Reloading the same file updates the elements of the same name in place. `NkUiEnregistrerInterface` and `NkUiChargerInterface` write and read back a screen. The compiled example is `Engine/Unkeny/exemples/interface_nkgui.cpp`.

### The rest, in the reference page

The kinds of elements, the anchors and the phones' safe area, the styles and themes, the translations, the saved settings and the layout per orientation are in [the game interface in detail](@/manuel/engine/unkeny-interface-reference).

### The benches

`UnkenyEditor --banc-interface` plays the "Scripts du HUD" scenario in the six languages and compares the six. `--banc-page-hud` tests the page, its timelines and the asset in the scene. `--banc-hud-appareils` runs a HUD on each device, in portrait and landscape, and checks that every corner stays at its margin from the safe area.
