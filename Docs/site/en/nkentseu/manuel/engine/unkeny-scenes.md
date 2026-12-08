---
titre: Unkeny: changing scenes during play
resume: How an Unkeny script (C++ or Blueprint) loads another scene during play, how the scene name is resolved, what happens when two scripts ask in the same frame, and how the built game carries all your scenes.
ordre: 50
menu: Changing scenes
rubrique: scene
cles: unkeny scene level open level loadscene load change built game player apk
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation: from the "Forest" scene to the "Cave" scene through a fade to black.](images/unkeny-scenes-transition.svg)
  Raison : a diagram at the top of the page, which does not show the interface.
-->

## Moving from one scene to another

This page teaches you to change **scene** (a level: the menu, the forest, the cave) during play. You also learn to give a scene its own script.

A script asks for the next scene, and Unkeny loads it right after the current frame.

**Step 1.** Keep your scenes in the **Contenu** (Content, the folder of your project where your files live), in its `Scenes` subfolder. They are already there if you saved them from the editor.

![The Content browser opened on the Scenes folder, which holds the scenes of the project.](images/unkeny-scenes-p2-dossier-scenes.webp)

**Step 2.** In a **Blueprint** (a script made of linked blocks), add the **Charger la scène (Open Level)** block. Type the scene name, for example `Niveau2`. In C++, write `LoadScene("Niveau2")`.

Unkeny first looks for `Contenu/Scenes/Niveau2.nkscene`. If two scenes share a name, write the full path. If the name is wrong, the game goes on, and the **Journal** (the log, the list of editor messages) tells you why.

## Dressing up the change

A **transition** is an effect between two scenes, such as a fade to black. Add the **Charger la scène avec une transition (Open Level)** block, or write `LoadScene("Niveau2", "cpp:Unkeny.FadeToBlack", 0.5f)`. The last number is the duration in seconds.

Unkeny ships five: the cut, the fade to black, the cross fade, the wipe and the slide.

## One script for the whole scene

A scene can have its own script. It holds what belongs to the whole level: the score, the timer, the winning rule.

**Step 1.** Click the **Monde** (World) tab of the **Détails** (Details, the right-hand panel).

**Step 2.** In the **Script de la scène** (scene script) card, pick your script in the **Script** field. When it is empty, the scene has no script.

![The World tab, with the scene script card outlined: its Script field says "(aucun)", meaning none.](images/unkeny-scenes-p1-script-de-scene.webp)

You can undo this with Ctrl+Z.

## Good to know

When you click Stop, the editor gives you back the scene you were editing, even if the game changed scene. When you build the game, every scene of the Contenu goes with it.

## Going further

- **Write your own transition**: a script class that receives WhenTransitionStarts, WhileTransitionRuns, WhenSceneLoaded and WhenTransitionEnds, and draws with `DrawScreenRectangle`, `DrawScreenLabel` and `DrawDepartureImage`.
- **Find the scene script** from another script: `SceneScript()` and `SceneScriptAs<MyLevel>()` in C++, the **Get Scene Script** node in Blueprint.
- **Inheritance**: a Blueprint can have a parent (another Blueprint or a C++ class), override its functions and call its event with **Call Parent Event**.
- **A scene name**: a short name, or a path inside the Contenu; an absolute path or a `..` is refused; case matters.
- **Random and sweep**: `Random()`, `RandomRange(min, max)`, `SetRandomSeed(seed)` and `SweepBy(delta, &result)`, which stops a fast object at the first wall.
- **The example**: `UnkenyEditor --exemple-scenes=MyFolder` writes a two-scene project with two transitions and an inherited level.
- **The proofs**: the editor's `--banc-scenes` bench and the real `UnkenyPlayer`.
