---
titre: Unkeny: export your game
resume: Export an Unkeny game for Windows with nothing to install, what C++ and C# need, what the game folder contains, and what your players can see in it.
ordre: 44
menu: Export your game
rubrique: demarrer
cles: unkeny export build windows game exe folder share distribute shipping development scripts encrypted secret key compiler clang c++ lua python angelscript blueprint c# mono
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## In short

Exporting turns your project into a game that anyone can start with a double-click, without Unkeny.

1. Open **Fichier** (File), then **Construire…** (Build).
2. Choose the **Windows** platform and the **Expédition** (Shipping) profile.
3. Click **Construire**.

At the end, Unkeny starts the exported game and checks that it reads your scene correctly. Then give away **the whole folder** of the game, not only the `.exe` file.

## Do you need to install anything?

It depends on the language of your scripts.

| Your scripts are in | To install on your computer |
| --- | --- |
| Blueprint, Lua, Python or AngelScript | nothing |
| C++ | the clang compiler (the one from MSYS2, for example) |
| C# | Mono; Unkeny then puts it in the game folder |

Your players never have anything to install.

## The engine is never recompiled

Unkeny comes with a player that is already compiled: a ready program that can read any Unkeny game. The export copies it under the name of your game, gives it your icon, then puts your scenes, images and sounds next to it. That is why it only takes a few seconds.

With C++ scripts, Unkeny compiles only **your** scripts, into a `Scripts.dll` file shipped with the game. Without clang, it tells you before it starts, and reminds you which languages do not need it.

## What the game folder contains

| File | What it is |
| --- | --- |
| `MyGame.exe` | the game |
| `assets/` | the scenes, images, sounds and interfaces |
| `assets/scripts.nkscelle` | your scripts, encrypted |
| `assets/Scripts.dll` | your compiled C++ scripts, if you have any |

## Your scripts are encrypted

In a game exported for Windows, your Lua, Python, AngelScript, C# and Blueprint scripts are locked in a single encrypted file. Nobody can open them with a text editor.

Each export draws a new key, specific to that game, and stores it in its `.exe`. Two games never share the same key. If the script file is modified, or comes from another game, the game refuses to load it.

**What this does not do.** The game must be able to read its own scripts, so its key travels with it. This stops the curious, not a determined expert. Never write a password or an online service key in a script.

**What is not encrypted:**

- scenes, images, sounds and interfaces;
- [data tables](@/manuel/engine/unkeny-tables-de-donnees), that is, their values;
- the scripts of a game exported for Android or for the Web.

## Check an exported game

In a terminal, from the game folder:

```text
MyGame.exe --verifier
```

The game reads all its content again and must write `JEU VERIFIE` (game checked). Otherwise, it names what is missing.

## Going further

- Send the game to a phone or to the browser: [Run on](@/manuel/engine/unkeny-lancer-sur).
- Declare C++ libraries: [script modules](@/manuel/engine/unkeny-modules-des-scripts).
- The **Développement** (Development) profile is for hunting a bug in your game. Alpha 1 does not ship its player: export with Expédition.
