# Kit NKXR {VERSION} : la réalité virtuelle et augmentée de Nkentseu

Pour Windows x86_64 (clang 18 et libc++, le compilateur de NKCode, llvm-mingw), pour macOS (le compilateur
d'Apple, libc++ ; Mac à puce Apple et Mac Intel, voir « Sur Mac ») et pour Linux x86_64 (clang et la libstdc++ du
système, voir « Sous Linux »), en Debug et en Release.
NKXR ouvre une session XR, donne la pose de la tête et de chaque œil, et soumet les images au casque. Sans casque,
il démarre en mode **simulateur** (une tête virtuelle) : tout se construit et se lance sur un ordinateur ordinaire.

## Ce kit, ou le kit R3D ?

- **Tu dessines avec NKRenderer** (les cours de rendu 3D) : prends le **kit R3D**. Il contient NKXR depuis sa
  version 1.1.0, avec un exemple `MonProjetVR`. N'ajoute pas ce kit-ci.
- **Tu dessines toi-même avec NKRHI, ou sans rendu** : ce kit suffit (NKXR et ses dépendances, jusqu'à NKWindow).

Chargés ensemble dans un même projet, R3D et NKXR ne se mélangent que s'ils viennent de la **même livraison**
(même numéro de version) : Jenga lie alors chaque module une seule fois. Deux livraisons différentes sont refusées,
avec le message `Le module NKCore vient de deux constructions differentes`.

## Ce qui change depuis la version précédente

Version {VERSION}, à la place de NKXR 1.0.0 (22 octobre 2026) :

- Construit avec le moteur de décembre 2026, dans la même livraison que R3D {VERSION}.
- Le numéro du kit se voit : Jenga écrit `[kit NKXR {VERSION}] charge depuis <dossier>` au chargement.
- La garde « un module, une origine » (voir plus haut).
- Ce LISEZMOI (où poser le kit, comment le projet le trouve, que faire s'il est introuvable).

## Où poser le kit, comment le projet le trouve

Pose le dossier `NKXR` dans le dossier `Kits` de ton projet (`MonProjet/Kits/NKXR/NKXR.jenga`), ou une fois
pour tous tes projets dans `%LOCALAPPDATA%\Jenga\kits\`. Puis, dans `MonProjet.jenga` :

```python
from Jenga import *

with workspace("MonProjet", location="."):
    configurations(["Debug", "Release"])
    loadkit("NKXR")
    with project("MonProjet"):
        consoleapp()
        language("C++")
        cppdialect("C++17")
        location(".")
        files(["src/**.cpp"])
        usenkxr()
```

N'écris pas `dependson(["NKCore"])` : les modules sont les bibliothèques du kit, `usenkxr()` les lie.

## Variables utiles

- `NK_XR_BACKEND=openxr` : un vrai casque par OpenXR (sinon, le simulateur).
- `NK_XR_SIM_POSE="lacet,tangage,x,y,z"` : fige la tête du simulateur.
- `NK_GFX_BACKEND` (vulkan, opengl, dx11, dx12) et `NK_GPU` (nvidia, amd, intel, dediee, integree, ou un numéro) :
  l'API et la carte graphique.

## « Introuvable » : que faire

`loadkit: kit 'NKXR' introuvable` : Jenga écrit chaque dossier fouillé. Vérifie que l'un d'eux contient
`NKXR/NKXR.jenga` (et pas `NKXR/NKXR/NKXR.jenga`), ou donne le chemin : `loadkit("C:/Cours/Kits/NKXR")`.

## Ce que le kit demande

Sous Windows : le compilateur de NKCode (clang 18, libc++) ou llvm-mingw 18, et Jenga 2.12.0 ou plus : celui de
NKCode 1.7.2. Sur Mac : macOS 12 ou plus, les outils de Xcode et Jenga 2.12.1 ou plus (voir « Sur Mac »). Sous
Linux : x86_64, glibc 2.35 ou plus (Ubuntu 22.04 ou plus récent), clang ou gcc, quelques paquets et Jenga 2.12.1 ou
plus (voir « Sous Linux »).

## Sur Mac (macOS 12 ou plus)

**Limite : ce kit macOS a été essayé sur les machines macOS de GitHub (puce Apple et Intel), pas encore sur un vrai
Mac. Sur Mac, la VR tourne en simulateur, sans casque** : `NK_XR_BACKEND=openxr` y est refusé avec le message
« Backend OpenXR non porté sur cette plateforme » (le programme le dit, il ne plante pas).

- L'archive de ton Mac (menu Pomme, « À propos de ce Mac ») : puce Apple, `...-macos-arm64-...zip` ; processeur
  Intel, `...-macos-x86_64-...zip`.
- Les outils de Xcode (`xcode-select --install`) et Jenga 2.12.1 ou plus : la commande `jenga` du terminal de NKCode
  pour Mac, ou `python3 -m Jenga` avec le dépôt https://github.com/Rihen-Universe/Jenga dans `PYTHONPATH`.
- Le dossier `NKXR` dans `MonProjet/Kits/`, ou une fois pour tous tes projets dans `~/.jenga/kits/`. Le
  `MonProjet.jenga` ci-dessus ne change pas. Puis `jenga build` et `jenga run`.
- Le simulateur tourne même sans fenêtre : la pose et le champ de vision de chaque œil arrivent par
  `LocateViews`, comme avec un casque.

Essayé sur les machines de GitHub avec ce kit seul et le Jenga publié : un projet VR écrit depuis zéro (construit,
lancé, l'image des deux yeux vérifiée : l'écart entre les yeux se voit).

## Sous Linux (x86_64)

**Limite : ce kit Linux a été essayé sur les machines Ubuntu 22.04 et 24.04 de GitHub, pas encore sur le poste d'un
apprenant. Sous Linux, la VR tourne en simulateur, sans casque** : `NK_XR_BACKEND=openxr` y est refusé avec le
message « Backend OpenXR non porté sur cette plateforme » (le programme le dit, il ne plante pas).

- L'archive : `NKXR-{VERSION}-linux-x86_64-...zip`, pour un Linux 64 bits avec la glibc 2.35 ou plus (Ubuntu 22.04
  ou plus récent ; seul Ubuntu a été essayé).
- Les paquets du système, une fois, dans un terminal (Ubuntu, Debian, Mint) :

```text
sudo apt update
sudo apt install clang python3 git unzip libx11-dev libxrandr-dev libxext-dev libgl1-mesa-dev libasound2-dev
```

- Jenga 2.12.1 ou plus : `git clone --branch v2.12.1 https://github.com/Rihen-Universe/Jenga ~/Jenga`, puis
  `export PYTHONPATH=~/Jenga` ; la commande est `python3 -m Jenga` (ou `alias jenga="python3 -m Jenga"`). Le
  LISEZMOI du kit R3D (section 9) le dit pas à pas.
- Le dossier `NKXR` dans `MonProjet/Kits/`, ou une fois pour tous tes projets dans `~/.jenga/kits/`. Le
  `MonProjet.jenga` ci-dessus ne change pas. Puis `jenga build` et `jenga run`. gcc convient aussi : seul, Jenga le
  prend ; avec clang, `jenga build --toolchain host-gcc`.
- Le simulateur tourne même sans fenêtre : la pose et le champ de vision de chaque œil arrivent par
  `LocateViews`, comme avec un casque.

Essayé sur les machines Ubuntu de GitHub avec ce kit seul, les paquets ci-dessus et le Jenga publié : un projet VR
écrit depuis zéro (construit, lancé, l'image des deux yeux vérifiée : l'écart entre les yeux se voit).
