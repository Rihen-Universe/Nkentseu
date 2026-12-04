---
titre: Unkeny: the C++ modules and libraries of scripts
resume: A project declares in its .nkprojet the Nkentseu modules and C++ libraries its scripts need; the editor (Play, hot reload) and the exported game (PC, Android) link them, and a forgotten module is named in the Log.
ordre: 47
cles: unkeny scripts c++ modules nkentseu library nkprojet scripts.modules scripts.sources scripts.inclure link registry archive kernel nkcontainers nkmath nkora named error
---

# The C++ modules and libraries of scripts

An Unkeny C++ script sees the script ABI (`Unkeny/Script/NkUnkenyScriptABI.h`), the Content and the packages. For it to
use a Nkentseu module (`NkVector`, `NkString`, `math::NkLcg32`...) or a C++ library of the game (the rules of a board
game, for instance), the project DECLARES it in its `.nkprojet` file.

## What goes in the .nkprojet

```
scripts.modules = NKContainers, NKMath
scripts.sources = %{depot}/Labo/NKORA/src/core; %{depot}/Labo/NKORA/src/rules
scripts.inclure = %{depot}/Labo/NKORA/src
```

- `scripts.modules`: Nkentseu modules, by their project name (NKContainers, NKMath, NKSerialization...). Their
  dependencies come along: the repository registry (`config/modules.jenga`) gives them.
- `scripts.sources`: C++ sources compiled WITH the scripts. A folder (all its `.cpp`, subfolders included) or one `.cpp`
  file. They are not scripts: the editor looks for no class in them and writes nothing next to them.
- `scripts.inclure`: the header folders of those sources.

Separate with `;` or `,`. Two tokens: `%{depot}` (the root of the Nkentseu repository) and `%{projet}` (the project
folder). A relative path starts from the project. A path with `..` is refused: write `%{depot}/...`, `%{projet}/...` or
an absolute path. The sources stay where they are: they are linked, never copied. A project that declares nothing
compiles exactly as before.

## What the editor does with it

- The scripts DLL (Play, hot reload) gets the header folders, the modules' `NKENTSEU_X_STATIC_LIB`, the library sources
  (as kept objects: only changed files are recompiled) and the module archives,
  `Build/Lib/<config>-<system>/<Module>.lib`, in link order.
- The archive configuration is the editor's (Debug or Release), or the other one when only it is complete; its defines
  follow (`_DEBUG DEBUG`, or `NDEBUG`), so structures keep the same size on both sides.
- A library `.cpp` or `.h` that changes starts a new compilation, like a script.
- The project's Jenga workspace (the one NKCode opens) gets the same sources and defines.

## What the exported game does with it

The sources and their header folders go into the game workspace (`UNKENY_JEU["scripts"]` and `["inclure"]`): Jenga
compiles them for each target, Android included. A declared module the player does not already link goes into
`UNKENY_JEU["modules"]`, and its `.jenga` is included.

## Named errors

In the Log, once:

- a module unknown to the registry: « module « NKFoo » inconnu du registre ... »;
- an archive not built yet: « l'archive du module « NKX » n'est pas construite ... construis-le une fois »;
- a `..` path, a missing folder or file.

And after a failed compilation, each missing `#include "NKX/..."` of a registry module the project does not declare:
« le module NKX n'est pas déclaré par le projet. Ajoute-le à scripts.modules dans le .nkprojet ».

## The proof

`UnkenyEditor --banc-modules-scripts`: (m1) NKContainers and NKMath in a script, played; (m2) the same script without a
declaration, the named error; (m3) a project library outside the Content, then (m3b) its `.cpp` changed, recompiled and
reloaded; (m4) the named refusals; (m5) the NKORA core (`Labo/NKORA/src`, linked, not copied) plays a whole Classic game
between four AIs. Counter-proofs (`NK_WS_MUTATION`): `cpp-declaration-ignoree` (the former editor) and
`cpp-sans-explication`.

## Playing a project without a window

`UnkenyEditor --projet=<folder> --jouer-essai=<frames> [--arret=<text>]` opens your project, compiles its scripts like
the Play button does (with the modules and libraries the `.nkprojet` declares), plays its scene at 60 frames per second
and writes each Journal line to the output (`[journal] ...`). It stops after `<frames>` frames, or as soon as a line
contains `<text>`. Exit code: 0 if everything compiled, with no script fault and, with `--arret`, if the text came; 1
otherwise; 2 if the project does not open. It is your game's bench, in continuous integration as on your machine.

Example: `Labo/NKORA_Unkeny/outils/banc_coup_par_coup.sh 237 <folder>` plays a NKORA game twice with the same seed, by
the core alone and then in Unkeny, and compares the two runs line by line (746 identical lines at seed 237). With the
falsified rule `nkora-regle-faussee`, the gap shows from the first capture.

A 4th argument picks the game played in Unkeny: `immediat` (the whole game on the first step), `anime` (the 2.5D board,
the `NkDe2D` die that rolls and lands on the face drawn by the rules, the pawns that slide, four AIs) or `doigt` (Red held
by a human, played by a simulated finger that goes through the same code as the real finger). Both animated modes also
check that every die landed on the rules' face ("DES : CONFORMES 414/414"). Counter-tests: `nkora-de-libre` (the face
is no longer imposed) and `nkora-prise-a-plat` (the finger picks pawns without the 2.5D projection).

## The ABIs of the Android APK

The game exported for Android carries arm64-v8a (phones) and x86_64 (the emulator) by default. For a phone-only APK, or
for older 32-bit phones, give the list when building:
`UnkenyEditor --construire=android --profil=expedition --abis=arm64-v8a ...` (or `--abis=arm64-v8a,armeabi-v7a`).
Without `--abis=`, the `NK_UNKENY_ABIS` variable (same form), otherwise both by default. The editor writes the list into
`UNKENY_JEU["abis"]`, which `Applications/UnkenyPlayer/UnkenyPlayer.jenga` reads first; an unknown ABI is refused
(code 2), not guessed.

A SINGLE ABI: Jenga ignores a one-ABI list and would take the machine's (x86_64). The editor therefore names the ABI in
Jenga's platform (`--platform android-arm64`, `android-arm`, `android-x86_64` or `android-x86`), for the build AND for
the package; the Journal says so: "ABI Android : arm64-v8a (plateforme Jenga android-arm64)".

The Release package is signed with the machine's debug key (`~/.android/debug.keystore`, by Jenga): fine for a trial,
not for the Play Store. armeabi-v7a does not build yet: Jenga compiles the whole workspace at API level 21 (it reads the
player's `androidminsdk(24)` only for the manifest), and in 32 bits, at that level, the NDK hides the `fseeko` and
`ftello` that NKLua calls.

## The scripts' journal on Android

On Android, the player itself sends the scripts' journal (`Print`) to `adb logcat`, as
`[script] [<entity>] <line>`; a script has nothing to add (also writing through `logger` would double every line).
Example: `adb logcat -d | grep -F "[Partie] [nkora]"` reads the run of `Labo/NKORA_Unkeny`.
