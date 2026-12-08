---
titre: Unkeny: try every feature, in Blueprint and in the five script languages
resume: The Unkeny test guide runs each feature the same way in Blueprint, C++, Lua, Python, C# and AngelScript, with the complete script, what you should see, and an editor test bench that proves every test.
ordre: 39
menu: Trial guide
rubrique: demarrer
cles: unkeny guide test try blueprint lua python c# angelscript c++ text scripts bench banc-guide events fields random sweep scenes transitions cameras 2.5d mirror flip dash ghost trail run on
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Model page for illustrations (07/12/2026): real editor captures, each one right after the sentence it shows, with its
caption below. The old figures are no longer displayed; their files stay in images/:
- ![The test path: open the test project, pick an object, add a script, click Play, watch the result.](images/unkeny-guide-essai-parcours.svg)
  Reason: a diagram at the top of the page, which does not show the interface.
- ![Unkeny's editor on the test scene: the objects on the left (Outliner), the scene in the middle, the Content panel at the bottom.](images/unkeny-guide-essai-editeur.webp)
  Reason: at the top of the page, far from the text it shows; replaced by the G01 ready scene (figure after the guide).
- ![An animated Blueprint graph: the "every frame" event triggers "Move the object", fed by the horizontal axis value.](images/unkeny-guide-essai-blueprint.svg)
  Reason: its nodes ("every frame", "Move the object") are not the guide's nodes.
- ![A real Blueprint graph in the editor (the UKBlob game): "Before First Frame" triggers "Set blobX" then "Set blobY", fed by "Find Entity By Name", "Get Position" and "Break Vec2".](images/unkeny-guide-essai-blueprint-capture.webp)
  Reason: the UKBlob graph, not a Blueprint of the guide; replaced by the G01_Evenements Blueprint.
- ![The ready scene G01_Evenements_pret_lua: Joueur chosen in the Outliner, its G01_Evenements (Lua) script in Details, Scripts, and the Play button.](images/unkeny-guide-essai-f1-scene-prete.webp)
  Reason : 1280 px wide, halved in the column, its labels were unreadable; split into two figures (f1a, f1b).
- ![The Journal during Play: the lines written by Print from the Lua script of Joueur.](images/unkeny-guide-essai-f3-journal-jouer.webp)
  Reason : 760 px wide, a bit small in the column; replaced by a 420 px crop (f3-journal-court).
-->

## What it is for

The **test guide** lets you try Unkeny's features one by one. Each test is done in six ways. The first is Blueprint (blocks joined by wires). The other five are script languages (small programs written as text): C++, Lua, Python, C# and AngelScript.

For each test, the guide tells you what you should see on screen. Nothing is promised without proof: a bench (an automatic test) plays every test and checks the result.

The editor itself is in French, so this page uses its French labels. Their English meaning comes in brackets the first time.

## Try it in three steps

**Step 1.** Open the test folder and run the `.bat` of your chapter. Then choose the **ready scene** (« scène prête »): the script is already in place, in the language you chose.

The other choice is to do everything yourself. A ready scene has a different name (`G01_Evenements_pret_lua.nkscene`) and never replaces the scene you edit.

**Step 2.** Press **Jouer** (Play), the green triangle at the top. Its tooltip says « Jouer la scène » (Play the scene). On the left, the Outliner (the list of the scene's objects) shows Cible (Target), Pion (Pawn) and Joueur (Player).

![The top bar: the Jouer button, framed, with its tooltip « Jouer la scène », and the Outliner listing Cible, Pion and Joueur.](images/unkeny-guide-essai-f1a-barre-jouer.webp)

**Step 3.** Choose **Joueur** in the Outliner. In the panel Détails (Details), open Scripts: you see the script already in place, `G01_Evenements`, in Lua.

![The Détails panel of Joueur: under Scripts, the script « 1. G01_Evenements » in Lua, framed.](images/unkeny-guide-essai-f1b-details-script.webp)

## Where the scripts are

Text scripts (`.lua`, `.py`, `.cs`, `.as`) are in the panel Contenu (Content), which lists the project's files, in the Scripts folder. When you press Jouer, the editor loads them.

![The Contenu panel, Scripts folder, filtered on G01: the same test in AngelScript, C++, C#, Lua, Blueprint and Python.](images/unkeny-guide-essai-f2-contenu-scripts.webp)

A script can write a message with `Print` (to write). The message arrives in the tab Journal (the list of messages), at the bottom of the editor, after the object's name.

![The Journal during Jouer: the lines written by Print from the Lua script of Joueur, including « G01 minuterie bip ».](images/unkeny-guide-essai-f3-journal-court.webp)

## The same names everywhere

The names are the same in the five languages. `BeforeFirstFrame` means "at the very start of the game". `WhenTimerFires` means "when the timer rings". `SetTimer` starts a timer.

In Blueprint, a node's title is that name cut into words. `BeforeFirstFrame` becomes **Before First Frame**. `Print` is **Print String**, and `SetTimer` is **Set Timer By Name**.

![The guide's G01_Evenements Blueprint: Before First Frame starts Set Timer By Name, then When Timer Fires starts Print String.](images/unkeny-guide-essai-f4-blueprint-g01.webp)

## The chapters

| Chapter | What it tries | The manual page |
| --- | --- | --- |
| G01 | events: the start, a timer, possession, an action (Jump) | [game events](@/manuel/engine/unkeny-evenements-du-jeu) |
| G02 | reading and writing a component field by its name | [game events](@/manuel/engine/unkeny-evenements-du-jeu) |
| G03 | replayable randomness (the seed) and moving with a sweep | [game events](@/manuel/engine/unkeny-evenements-du-jeu) |
| G04 | changing scene | [scenes](@/manuel/engine/unkeny-scenes) |
| G05 | a transition you write yourself | [scenes](@/manuel/engine/unkeny-scenes) |
| G06 | the scene script, and Blueprint inheritance (Call Parent Event) | [scenes](@/manuel/engine/unkeny-scenes) |
| G07 | cameras: the main one, the refusal, the tilt, the slide | [cameras](@/manuel/engine/unkeny-cameras-2d), [in scripts](@/manuel/engine/unkeny-cameras-scripts) |
| G08 | 2.5D: a pawn that jumps | [2.5D](@/manuel/engine/unkeny-2-5d) |
| G09 | the mirror: facing the way you go | [the mirror](@/manuel/engine/unkeny-miroir-et-mobile) |
| G10 | Dash, Ghost and Trail | [abilities](@/manuel/engine/unkeny-capacites-2d) |
| G11 | Run on a phone, an emulator or the browser | [Run on](@/manuel/engine/unkeny-lancer-sur) |
| G12 | Play and Simulate: the world running with no pawn, the stop that restores the scene, switching between them | [Play and Simulate](@/manuel/engine/unkeny-jouer-et-simuler) |

## Going further

Everything below is for checking the guide, not for trying it.

The bench starts from the repository root, without a window (`NK_FENETRE_CACHEE=1`) and with a separate profile (`NK_UNKENY_DOSSIER_UTILISATEUR`):

```text
UnkenyEditor --banc-guide
```

| Variable | What it does |
| --- | --- |
| `NK_GUIDE_ESSAIS` | the test folder; the bench writes the project `Projet\` there |
| `NK_GUIDE_CHAPITRE` | `G03` for a single chapter |
| `NK_GUIDE_NOEUDS=1` | writes the title and category of each Blueprint node, as the editor shows them |
| `NK_WS_MUTATION=guide-sans-script` | the counter-test: no script is placed, everything must turn red |
| `NK_WS_MUTATION=guide-pret-sans-script` | the counter-test of the ready scenes: saved before the script was placed, every line must turn red |
| `NK_WS_MUTATION=sc9_editeur_sans_texte` | loading the text scripts is blocked: text tests turn red, C++ and Blueprint tests stay green |

- Each run saves the chapter's ready scene, opens it from its file and replays it without placing anything. The line is `[OK]` only if the chapter's result is there too.
- One line per chapter and per language: `[OK]`, `[ECHEC]` (with `pourquoi :` and `chargement refuse :`), or `INDETERMINE (Mono absent)` for C# without Mono.
- G12 (Jouer et Simuler) is a single run, in Lua.
- The exit code is 0 when everything the guide promises holds. On 2 December 2026: 60 tests passed out of 60; without a script, 60 failures out of 60.
- The guide's Blueprints are built node by node, then saved and compiled by the editor. A node that changes name or pin makes the bench fail.
- Randomness is checked in all six languages: with the same seed, the same draw everywhere.
