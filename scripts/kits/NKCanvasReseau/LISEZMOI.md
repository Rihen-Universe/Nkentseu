# Kit NKCanvasReseau {VERSION} : NKCanvas, NKGui, NKAudio et NKNetwork

Pour Windows x86_64 (clang 18 et libc++, le compilateur de NKCode, llvm-mingw) et pour macOS (AppleClang de Xcode,
libc++), en Debug et en Release. Prenez l'archive de votre système : `...-windows-x86_64-...zip`,
`...-macos-arm64-...zip` (Mac à puce Apple) ou `...-macos-x86_64-...zip` (Mac à processeur Intel).
Le kit des jeux et outils 2D : une fenêtre et son dessin (NKCanvas), des widgets (NKGui), le son (NKAudio) et le
réseau (NKNetwork, deux joueurs en réseau local). Il contient les en-têtes (`include/`), les bibliothèques
(`lib/`), la fonction d'usage `usenkcanvasreseau()` (`NKCanvasReseau.jenga`) et un exemple (`Exemples/`).

## Ce qui change depuis la version précédente

Version {VERSION}, à la place de NKCanvasReseau 1.0.1 (24 novembre 2026) :

- Construit avec le moteur de décembre 2026.
- Nouveau : le kit pour macOS, Mac à puce Apple (arm64) et Mac Intel (x86_64).
- Le numéro du kit se voit : Jenga écrit `[kit NKCanvasReseau {VERSION}] charge depuis <dossier>` au chargement.
- Un exemple prêt à construire : `Exemples/MonProjetCanvas` (un panneau, un bouton, une glissière, un champ).
- Ce LISEZMOI : où poser le kit, comment le projet le trouve, que faire s'il est introuvable.
- Deux kits qui portent les mêmes modules ne se mélangent que s'ils viennent de la même livraison (sinon : refus
  avec un message clair, au lieu d'un mélange silencieux).

## 1. Où décompresser

Décompressez l'archive : elle contient un dossier `NKCanvasReseau`. Posez ce dossier dans le dossier `Kits` de
votre projet :

```text
MonProjet/
    MonProjet.jenga
    src/main.cpp
    Kits/
        NKCanvasReseau/     <- le dossier du kit (il contient NKCanvasReseau.jenga)
```

Un chemin avec des espaces ou des accents convient. Autre possibilité, pour tous vos projets : copiez le dossier
une seule fois dans `%LOCALAPPDATA%\Jenga\kits\`.

## 2. Comment le projet trouve le kit

```python
from Jenga import *

with workspace("MonProjet", location="."):
    configurations(["Debug", "Release"])
    loadkit("NKCanvasReseau")          # charge Kits/NKCanvasReseau/NKCanvasReseau.jenga
    with project("MonProjet"):
        consoleapp()
        language("C++")
        cppdialect("C++17")
        location(".")
        files(["src/**.cpp"])
        usenkcanvasreseau()            # en-têtes et bibliothèques du kit
```

`loadkit` cherche, dans l'ordre : à côté du `.jenga`, dans `kitpaths(...)`, dans la variable `JENGA_KITS`, dans
`%LOCALAPPDATA%\Jenga\kits`, à la racine de l'espace, puis dans `Kits/` et `kits/`. N'écrivez pas
`dependson(["NKCanvas"])` : les modules sont les bibliothèques du kit, `usenkcanvasreseau()` les lie. Il n'y a pas
de `nkentseu.jenga` dans le kit : c'est normal, ce fichier sert à construire le moteur, pas à l'utiliser.

## 3. Essayer l'exemple

1. Copiez `NKCanvasReseau/Exemples/MonProjetCanvas` où vous voulez.
2. Copiez le dossier `NKCanvasReseau` (le kit entier) dans `MonProjetCanvas/Kits/`.
3. Dans un terminal ouvert dans `MonProjetCanvas` :

```text
jenga build
jenga run
```

## 4. « Introuvable » : que faire

- **`loadkit: kit 'NKCanvasReseau' introuvable. Endroits fouilles ...`** : vérifiez que l'un des dossiers cités
  contient `NKCanvasReseau/NKCanvasReseau.jenga` (et pas un dossier de trop), ou donnez le chemin :
  `loadkit("C:/Cours/Kits/NKCanvasReseau")` (des `/`, pas des `\`).
- **`name 'usenkcanvasreseau' is not defined`** : la ligne `loadkit(...)` manque, ou elle est après le projet.
- **`'NKCanvas/...h' file not found`** : `usenkcanvasreseau()` manque dans le projet.

## 5. Choisir l'API ou la carte

```text
set NK_GFX_BACKEND=opengl      (ou vulkan, dx11, dx12, software)
set NK_GPU=dediee              (ou integree, ou un numero : 0, 1...)
jenga run
```

Sous macOS, dans le Terminal : `export NK_GFX_BACKEND=metal` (ou opengl, software), puis `jenga run`.

## 6. Ce que le kit demande

- Windows : le compilateur de NKCode (clang 18, libc++) ou llvm-mingw 18, et Jenga 2.12.0 ou plus : celui de
  NKCode 1.7.2 (éprouvé avec ce kit).
- macOS 12 ou plus : Xcode ou ses outils en ligne de commande (`xcode-select --install`), Python 3 et Jenga 2.12.0
  ou plus. Limite : essayé sur les machines macOS de GitHub (puce Apple et Intel), avec un projet écrit depuis
  zéro et l'exemple, pas encore sur un vrai Mac.
