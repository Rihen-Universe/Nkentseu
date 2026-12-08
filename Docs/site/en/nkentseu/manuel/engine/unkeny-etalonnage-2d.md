---
titre: "Unkeny: 2D color grading of a scene (contrast, saturation, tone curve)"
resume: Each scene can carry its own color grading, a setting of contrast, saturation and tone curve. It is set in the World tab, below Lighting. It is computed on the CPU, so the same image comes out on every backend, in the viewport as in the exported game. A scene without grading keeps exactly its image.
ordre: 56
menu: 2D color grading
rubrique: rendu
cles: unkeny color grading 2d contrast saturation tone curve tone mapping aces reinhard neutral mood style scene world etalonnage
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
  Raison : a diagram or an old capture at the top of the page, replaced by the figures of this page.
-->

## Giving a mood to the whole scene

This page teaches you to change the colors of your whole scene at once. It is the **grading** (a setting of the colors of the whole image).

**Step 1.** Open the **Monde** (World) tab of the **Détails** (Details, the right-hand panel). Find the **Étalonnage 2D (facultatif)** (2D grading, optional) card. Fold the cards above it if it is too low.

**Step 2.** Tick **Activer l'étalonnage** (Turn grading on). Three settings appear.

**Step 3.** Choose the **Courbe de tons** (Tone curve, the way the lights and the darks are spread). **ACES (film)** gives a cinema look.

![Before and after: the tone curve goes from Aucune (None) to ACES (film).](images/unkeny-etalonnage-2d-p1-courbe.webp)

**Step 4.** Raise the **Contraste** (Contrast). Above 1, the image is harder. Here it is 1.70.

![Before and after: the contrast goes from 1.00 to 1.70.](images/unkeny-etalonnage-2d-p2-contraste.webp)

**Step 5.** Lower the **Saturation** (Saturation). At 0, the image is grey. Above 1, the colors are more vivid.

![Before and after: the saturation goes from 1.00 to 0.00.](images/unkeny-etalonnage-2d-p3-saturation.webp)

## Good to know

Each setting is undone with Ctrl+Z. The grading belongs to the scene: two levels can have two moods.

## Going further

**What it is for**
You finished a level and want to give it a mood: more contrast for a cave, brighter colors for a beach, a softer
image for a title screen. You do not repaint every sprite: you set the scene's **color grading** once, and the
whole scene changes.

The grading belongs to the **scene**. Two levels of the same game can have two moods.

**Where to set it**
The editor interface is in French; the names below are the ones you will see on screen, with their meaning.

1. Open your scene, then the **Monde** (World) tab of the Details panel.
2. Below the Lighting card, find the **Étalonnage 2D (facultatif)** card (2D color grading, optional).
3. Tick **Activer l'étalonnage** (enable grading). Three settings appear:
   - **Courbe de tons** (tone curve): **Aucune** (none, the default), **ACES (film)**, **Neutre** (neutral) or
     **Reinhard**. The curve redistributes highlights and shadows; "Aucune" leaves the tones as they are.
   - **Contraste** (contrast): from 0.5 to 2. At 1 nothing changes; above, the image is harder; below, softer.
   - **Saturation**: from 0 to 2. At 1 nothing changes; at 0 the image is grey; above 1, more vivid.

When the box is unticked, the card reads "Éteint : la scène se dessine telle quelle." (off: the scene is drawn
as is).

Every change is undone with **Ctrl+Z**, like those of the Lighting card: the grading is part of the scene
snapshot kept by the undo stack.

**What you can expect**
- **The same image everywhere.** The grading is computed on the CPU, before anything is sent to the graphics
  card. The editor viewport and the exported game (UnkenyPlayer) go through the same game drawing: they render
  the same image, whatever the graphics backend (OpenGL, Vulkan, DirectX, software).
- **Nothing changes without you.** A scene that keeps the factory setting (off, Aucune, 1 and 1) is saved
  **without** the `etalonnage` key: its file stays as before, and its image stays the same, pixel for pixel.
  When off, the grading does not touch the image, even if you changed a setting before unticking it.
- **The curve in the file** is a number: 0 for ACES, 1 for Neutre, 2 for Reinhard, 3 for Aucune. Without this
  number, the engine uses Aucune.
- **What is graded**: the scene and its lit effects (shapes, sprites, soft bodies, smoke). The light map and the
  emissive effects (fire) come **after**: your light keeps its color.

**Limits, and what they cost**
A tinted sprite (an image multiplied by a color) cannot be graded by correcting its color alone: the result would
be approximate. Unkeny therefore computes graded **variants** of the image, kept in a cache and recomputed only
when the setting or the tint changes.

- **8 tints per image** are handled at no particular cost; at most **64 variants** per image.
- Memory budget: at most **64 MiB** of variants per source image and **256 MiB** for the whole scene.
- Beyond these caps, or for a textured mesh with different colors per vertex, the commands involved are
  **rasterized exactly on the CPU**: the image stays right, the computation is slower. The result is cached as
  long as the vertices do not move.
- An **animated tint** recomputes its variant every frame: that is the price of a changing color.

Measured order of magnitude (Release, UKBlob level 4, the heaviest, 1280 x 720 viewport, contrast 1.2 and
saturation 1.2): **0.76 ms** more per frame in steady state. Without the cache, the same level would cost more
than 170 ms per frame: the cache is what makes grading usable in a game.

**See also**
- The page "Unkeny: sprite normal maps and 2D lighting".
- The Unkeny scenes page.

