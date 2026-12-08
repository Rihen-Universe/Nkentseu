---
titre: Unkeny: the C++ modules and libraries of scripts
resume: A project declares in its .nkprojet the Nkentseu modules and C++ libraries its scripts need; the editor (Play, hot reload) and the exported game (PC, Android) link them, and a forgotten module is named in the Log.
ordre: 47
menu: C++ modules
rubrique: scripts
cles: unkeny scripts c++ modules nkentseu library nkprojet scripts.modules scripts.sources scripts.inclure link registry archive kernel nkcontainers nkmath nkora named error
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page redone on the model of unkeny-guide-essai (07/12/2026): the full technical text is kept in "Going further". The old figure is removed from the display; its file stays in images/:
- ![The .nkprojet declares modules and libraries; the editor and the exported game link them, and a forgotten module is named in the Log.](images/unkeny-modules-des-scripts.svg)
  Reason: a diagram, not the screen; the .nkprojet file is shown as a code block (more exact than an image) and the Journal capture is real.
- ![The Journal during Jouer (Play): the editor writes its messages there, including the name of a forgotten module.](images/unkeny-guide-essai-f3-journal-court.webp)
  Reason: it showed the Print lines of the trial guide, not the "undeclared module" error the sentence talks about (inexact). Replaced by a real capture of the error (trial project copied on E:).
-->

# The C++ modules and libraries of scripts

This page teaches you to tell your project which Nkentseu modules and C++ libraries your C++ scripts may use.

A **module** is a ready-made piece of Nkentseu, like NKContainers (lists) or NKMath (calculations). A **library** is a folder of C++ code that comes from you, for example the rules of a board game. The **.nkprojet** is the file that describes your project.

## Declare what you need

Open your project's `.nkprojet` file with a text editor. Add the lines you need, one per idea.

```
scripts.modules = NKContainers, NKMath
scripts.sources = %{depot}/Labo/NKORA/src/core; %{depot}/Labo/NKORA/src/rules
scripts.inclure = %{depot}/Labo/NKORA/src
```

- `scripts.modules` lists Nkentseu modules, by their project name. Their dependencies come along.
- `scripts.sources` lists `.cpp` files or folders of `.cpp`, compiled with your scripts.
- `scripts.inclure` lists the header folders (the `.h` files) of those sources.

Separate the items with `;` or `,`. Write `%{depot}` for the root of the Nkentseu repository and `%{projet}` for your project folder. If you declare nothing, your project compiles as before.

## See if it works

Click **Jouer** (Play). The editor compiles your scripts with what you declared. If a module is missing, the **Journal** (the panel that shows the messages of the editor and of your game) names it.

Here is what the Journal shows when a script contains `#include "NKMath/NkMath.h"` while NKMath is not in `scripts.modules`:

![One Journal line: « le module NKMath n'est pas déclaré par le projet. Ajoute-le à scripts.modules dans le .nkprojet ». The line continues to the right, outside the frame.](images/unkeny-modules-des-scripts-erreur.webp)

If the message says "le module NKX n'est pas déclaré par le projet", add NKX to `scripts.modules`, then click Jouer again.

## Going further

### The path rules

A relative path starts from the project folder. A path with `..` is refused. Write `%{depot}/...`, `%{projet}/...` or an absolute path.

The sources stay where they are: they are linked, never copied. They are not scripts: the editor looks for no class in them and writes nothing next to them. For `scripts.modules`, the repository registry (`config/modules.jenga`) gives the dependencies. A folder in `scripts.sources` counts all its `.cpp`, subfolders included.

A C++ script sees the script ABI (`Unkeny/Script/NkUnkenyScriptABI.h`), the Contenu (Content: the project's files) and the packages.

### What the editor does

The scripts DLL (used by Jouer and hot reload) gets the header folders and the modules' `NKENTSEU_X_STATIC_LIB`. It also gets the library sources, kept as objects: only changed files are recompiled. The module archives, `Build/Lib/<config>-<system>/<Module>.lib`, follow in link order.

The archive configuration is the editor's (Debug or Release), or the other one when only it is complete. Its defines follow (`_DEBUG DEBUG`, or `NDEBUG`). So structures keep the same size on both sides.

A library `.cpp` or `.h` that changes starts a new compilation, like a script. The project's Jenga workspace (the one NKCode opens) gets the same sources and defines.

### What the exported game does

The sources and their header folders go into the game workspace (`UNKENY_JEU["scripts"]` and `["inclure"]`). Jenga compiles them for each target, Android included. A declared module the player does not already link goes into `UNKENY_JEU["modules"]`, and its `.jenga` is included.

### Named errors

In the Journal, once:

- a module unknown to the registry: « module « NKFoo » inconnu du registre ... »;
- an archive not built yet: « l'archive du module « NKX » n'est pas construite ... construis-le une fois »;
- a `..` path, a missing folder or file.

After a failed compilation, each missing `#include "NKX/..."` is also reported. It points to a registry module the project does not declare: « le module NKX n'est pas déclaré par le projet. Ajoute-le à scripts.modules dans le .nkprojet ».

### The proof

`UnkenyEditor --banc-modules-scripts` plays five tests.

- (m1) NKContainers and NKMath in a script, played.
- (m2) The same script without a declaration: the named error.
- (m3) A project library outside the Contenu, then (m3b) its `.cpp` changed, recompiled and reloaded.
- (m4) The named refusals.
- (m5) The NKORA core (`Labo/NKORA/src`, linked, not copied) plays a whole Classic game between four AIs.

The counter-proofs (`NK_WS_MUTATION`) are `cpp-declaration-ignoree` (the former editor) and `cpp-sans-explication`.

### Playing a project without a window

`UnkenyEditor --projet=<folder> --jouer-essai=<frames> [--arret=<text>]` opens your project. It compiles its scripts like the Jouer button, with the modules and libraries of the `.nkprojet`. It plays the scene at 60 frames per second and writes each Journal line to the output (`[journal] ...`).

It stops after `<frames>` frames, or as soon as a line contains `<text>`. The exit code is 0 if everything compiled, with no script fault and, with `--arret`, if the text came. It is 1 otherwise, and 2 if the project does not open. It is your game's bench (an automatic test), in continuous integration as on your machine.

Example: `Labo/NKORA_Unkeny/outils/banc_coup_par_coup.sh 237 <folder>` plays a NKORA game twice with the same seed. It plays it by the core alone, then in Unkeny, and compares the two runs line by line: 746 identical lines at seed 237. With the falsified rule `nkora-regle-faussee`, the gap shows from the first capture.

A 4th argument picks the game played in Unkeny.

- `immediat`: the whole game on the first step.
- `anime`: the 2.5D board, the `NkDe2D` die that rolls and lands on the face drawn by the rules, the pawns that slide, four AIs.
- `doigt`: Red held by a human, played by a simulated finger that goes through the same code as the real finger.

Both animated modes also check that every die landed on the rules' face ("DES : CONFORMES 414/414"). The counter-tests are `nkora-de-libre` (the face is no longer imposed) and `nkora-prise-a-plat` (the finger picks pawns without the 2.5D projection).

### The ABIs of the Android APK

The game exported for Android carries arm64-v8a (phones) and x86_64 (the emulator) by default. For a phone-only APK, or for older 32-bit phones, give the list when building: `UnkenyEditor --construire=android --profil=expedition --abis=arm64-v8a ...` (or `--abis=arm64-v8a,armeabi-v7a`).

Without `--abis=`, the `NK_UNKENY_ABIS` variable (same form) is read, otherwise both by default. The editor writes the list into `UNKENY_JEU["abis"]`, which `Applications/UnkenyPlayer/UnkenyPlayer.jenga` reads first. An unknown ABI is refused (code 2), not guessed.

A SINGLE ABI: Jenga ignores a one-ABI list and would take the machine's (x86_64). The editor therefore names the ABI in Jenga's platform (`--platform android-arm64`, `android-arm`, `android-x86_64` or `android-x86`). It does so for the build AND for the package. The Journal says so: "ABI Android : arm64-v8a (plateforme Jenga android-arm64)".

The Release package is signed with the machine's debug key (`~/.android/debug.keystore`, by Jenga). It is fine for a trial, not for the Play Store. armeabi-v7a does not build yet: Jenga compiles the whole workspace at API level 21 (it reads the player's `androidminsdk(24)` only for the manifest). In 32 bits, at that level, the NDK hides the `fseeko` and `ftello` that NKLua calls.

### The scripts' journal on Android

On Android, the player itself sends the scripts' journal (`Print`) to `adb logcat`, as `[script] [<entity>] <line>`. A script has nothing to add: also writing through `logger` would double every line.

Example: `adb logcat -d | grep -F "[Partie] [nkora]"` reads the run of `Labo/NKORA_Unkeny`.
