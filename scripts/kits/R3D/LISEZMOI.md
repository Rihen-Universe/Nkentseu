# Kit R3D {VERSION} : NKRenderer, NKAudio et NKXR

Pour Windows x86_64 (clang 18 et libc++, le compilateur de NKCode, llvm-mingw), pour macOS (le compilateur
d'Apple, libc++ ; Mac à puce Apple et Mac Intel, voir la section 8) et pour Linux x86_64 (clang et la libstdc++ du
système, voir la section 9), en Debug et en Release.
Le kit contient les en-têtes (`include/`), les bibliothèques (`lib/`), les ressources lues à l'exécution
(`Resources/NKRenderer/` : nuanceurs et tables LTC), la fonction d'usage `user3d()` (`R3D.jenga`) et deux exemples
(`Exemples/`). Aucun fichier du dépôt Nkentseu n'est nécessaire.

## Ce qui change depuis la version précédente

Version {VERSION}, à la place du kit R3D des cours du 22 octobre 2026 (sans numéro, compté 1.0.0) :

- **Nouveau : le kit pour macOS** (section 8), Mac à puce Apple (arm64) et Mac Intel (x86_64).
- **Nouveau : le kit pour Linux x86_64** (section 9), Ubuntu 22.04 ou plus récent ; la VR y tourne en simulateur.
- **NKXR est dans le kit.** La réalité virtuelle se construit avec le seul kit R3D (exemple `MonProjetVR`). Un kit
  NKXR d'une AUTRE livraison chargé en plus est refusé avec un message clair : deux constructions différentes des
  mêmes modules ne se mélangent plus en silence.
- **Les tables LTC sont dans le kit** (`Resources/NKRenderer/LUT`). Le message « Table LTC absente ou invalide ...
  (0 octets) » venait de leur absence. Le moteur dit maintenant « introuvable » pour un fichier absent.
- **La fenêtre noire est corrigée** (cours « Ma salle », étapes 3 et 5). Le dessin à plat (`GetRender2D()`) n'avait
  de projection que si le programme appelait `Begin(cmd, largeur, hauteur)`, ce que rien ne disait : tout le 2D
  disparaissait et la fenêtre ne montrait que sa couleur de fond, sur toutes les API (la capture hors écran, elle,
  était juste). Le moteur pose maintenant la projection de la fenêtre à chaque image ; un `Begin()` explicite garde
  la main (caméra 2D). Ton code ne change pas.
- **Choisir la carte graphique** : la variable `NK_GPU` (section 6). Le journal Vulkan dit la carte retenue.
- **Le numéro du kit se voit** : Jenga écrit `[kit R3D {VERSION}] charge depuis <dossier>` au chargement.
- **Deux exemples prêts à construire** : `Exemples/MonProjetR3D` (3D) et `Exemples/MonProjetVR` (NKXR avec NKRenderer).

## 1. Où décompresser

Décompresse l'archive : elle contient un dossier `R3D`. Pose ce dossier dans le dossier `Kits` de ton projet :

```text
MonProjet/
    MonProjet.jenga
    src/main.cpp
    Kits/
        R3D/          <- le dossier du kit (il contient R3D.jenga)
```

Un chemin avec des espaces ou des accents convient (`C:\Users\Prénom Nom\Documents\Cours\MonProjet`).

Autre possibilité, pour tous tes projets à la fois : copie le dossier `R3D` une seule fois dans
`%LOCALAPPDATA%\Jenga\kits\` (tape ce chemin dans la barre d'adresse de l'explorateur).

## 2. Comment le projet trouve le kit

Dans `MonProjet.jenga`, une ligne charge le kit, une autre le branche dans le projet :

```python
from Jenga import *

with workspace("MonProjet", location="."):
    configurations(["Debug", "Release"])
    loadkit("R3D")                 # charge Kits/R3D/R3D.jenga
    with project("MonProjet"):
        consoleapp()
        language("C++")
        cppdialect("C++17")
        location(".")
        files(["src/**.cpp"])
        user3d()                   # en-têtes, bibliothèques, ressources à côté de l'exe
```

`loadkit("R3D")` cherche, dans l'ordre : à côté du `.jenga`, dans les dossiers donnés par `kitpaths(...)`, dans
la variable `JENGA_KITS`, dans `%LOCALAPPDATA%\Jenga\kits`, à la racine de l'espace, puis dans `Kits/` et `kits/`.

N'écris **pas** `dependson(["NKCore"])` ni `include(".../NKCore.jenga")` : les modules (NKCore, NKRenderer...)
ne sont pas des projets de ton espace, ce sont les bibliothèques du kit, et `user3d()` les lie toutes. Il n'y a
pas de `nkentseu.jenga` dans le kit : c'est normal, ce fichier sert à construire le moteur, pas à l'utiliser.

## 3. Essayer les exemples

1. Copie `R3D/Exemples/MonProjetR3D` où tu veux (par exemple dans `Documents\Cours\`).
2. Copie le dossier `R3D` (le kit entier) dans `MonProjetR3D/Kits/`.
3. Dans un terminal ouvert dans `MonProjetR3D` :

```text
jenga build
jenga run
```

Sous NKCode : menu Fichier, « Ouvrir un workspace (.jenga)... », choisis `MonProjetR3D.jenga`, puis construis
et lance comme d'habitude (NKCode appelle le même `jenga build`). Les deux commandes ci-dessus sont la voie éprouvée.

La fenêtre montre un sol clair, un cube jaune et une sphère bleue. `MonProjetVR` se prépare de la même façon : la
fenêtre montre ce que voit chaque œil d'un casque simulé (aucun casque n'est nécessaire).

## 4. Un projet à partir de zéro

1. Crée un dossier `MonProjet`, avec un dossier `src` et un dossier `Kits`.
2. Pose le dossier `R3D` dans `Kits`.
3. Écris `MonProjet.jenga` comme à la section 2, et ton `src/main.cpp` (pars de celui de `MonProjetR3D`).
4. `jenga build`, puis `jenga run`.

## 5. « Introuvable » : que faire

- **`loadkit: kit 'R3D' introuvable. Endroits fouilles, dans l'ordre : ...`** : Jenga écrit chaque dossier où il a
  cherché. Vérifie que l'un d'eux contient `R3D/R3D.jenga` (et pas `R3D/R3D/R3D.jenga` : une décompression a pu
  ajouter un dossier de trop). Ou donne le chemin : `loadkit("C:/Cours/Kits/R3D")` (des `/`, pas des `\`).
- **`name 'user3d' is not defined`** : la ligne `loadkit("R3D")` manque, ou elle est après le projet.
- **`'NKCore/...h' file not found`** : `user3d()` manque dans le projet.
- **`depends on unknown project 'NKCore'`** : retire `dependson(["NKCore"])` (voir la section 2).
- **`Le module NKCore vient de deux constructions differentes`** : tu charges deux kits de livraisons
  différentes. Prends des kits de la même livraison, ou le seul kit R3D (il contient NKXR).

## 6. Fenêtre noire, choisir l'API ou la carte

Avec ce kit, une fenêtre qui ne montre que sa couleur de fond n'a plus la cause du 22 octobre (voir plus haut).
Pour essayer une autre API ou une autre carte, deux variables d'environnement, à poser avant de lancer le programme
(dans un terminal `cmd`) :

```text
set NK_GFX_BACKEND=opengl      (ou vulkan, dx11, dx12)
set NK_GPU=nvidia          (ou amd, intel, dediee, integree, ou un numero : 0, 1...)
jenga run
```

`NK_GFX_BACKEND` choisit l'API essayée en premier ; `NK_GPU` choisit la carte (utile sur un portable à deux
cartes, Intel et NVIDIA). Le journal du programme dit l'API et la carte retenues. Si la fenêtre reste noire,
envoie ce journal à ton formateur, avec le numéro du kit ({VERSION}).

## 7. Ce que le kit demande

- Sous Windows : le compilateur de NKCode (clang 18, libc++) ou llvm-mingw 18. Un autre compilateur (MSVC, gcc de
  MSYS2) ne lie pas ces bibliothèques.
- Sur Mac : macOS 12 ou plus, les outils de Xcode et Jenga 2.12.1 ou plus (section 8).
- Sous Linux : x86_64, glibc 2.35 ou plus (Ubuntu 22.04 ou plus récent), clang ou gcc, les paquets de la section 9
  et Jenga 2.12.1 ou plus.
- Jenga 2.12.0 ou plus : celui de NKCode 1.7.2 (éprouvé avec ce kit).
- Le ciel physique « Prague » n'est pas dans le kit (19 Mo) : le ciel par défaut fonctionne sans lui.

## 8. Sur Mac (macOS 12 ou plus)

**Limite, dite d'abord : ce kit macOS a été essayé sur les machines macOS de GitHub (puce Apple et Intel), pas
encore sur un vrai Mac. Sur Mac, la VR tourne en simulateur, sans casque.** Si quelque chose ne marche pas chez
toi, envoie le journal à ton formateur avec le numéro du kit ({VERSION}).

1. **Prends l'archive de ton Mac** (menu Pomme, « À propos de ce Mac ») : « Puce Apple M1, M2... » :
   `R3D-{VERSION}-macos-arm64-appleclang-libcxx-statique.zip` ; « Processeur Intel » :
   `R3D-{VERSION}-macos-x86_64-appleclang-libcxx-statique.zip`.
2. **Les outils** : ceux de Xcode, une fois (dans le Terminal : `xcode-select --install`), et Jenga 2.12.1 ou plus.
   Dans NKCode pour Mac, le terminal intégré a déjà la commande `jenga`. Sans NKCode : Python 3, puis
   `git clone https://github.com/Rihen-Universe/Jenga` et, dans chaque Terminal,
   `export PYTHONPATH=<le dossier Jenga cloné>` ; la commande devient `python3 -m Jenga` au lieu de `jenga`.
3. **Le dossier du kit** : comme sous Windows (sections 1 et 2), le dossier `R3D` dans `MonProjet/Kits/`, ou une
   fois pour tous tes projets dans `~/.jenga/kits/` (ton dossier personnel, puis `.jenga/kits`). Le
   `MonProjet.jenga` de la section 2 ne change pas.
4. **Construire et lancer** (le projet de la section 4, ou les exemples de la section 3) :

```text
jenga build
jenga run
```

5. **L'API graphique** : Metal d'abord, puis OpenGL, puis le rendu logiciel ; Vulkan n'est pas dans ce kit. Pour en
   essayer une autre, avant `jenga run` : `export NK_GFX_BACKEND=opengl` (ou `metal`, `software`).
6. **La VR** (exemple `MonProjetVR`) : le simulateur de NKXR, la tête virtuelle, sans casque. `NK_XR_BACKEND=openxr`
   (un vrai casque) est refusé sur Mac avec le message « Backend OpenXR non porté sur cette plateforme » : le
   programme le dit et s'arrête proprement.

Ce qui a été essayé sur les machines de GitHub, avec ce kit seul et le Jenga publié, dans un dossier
`Élève Test/Documents/Cours Mac` (espaces et accents) : un projet 3D écrit depuis zéro (construit, lancé, son image
vérifiée), un projet VR écrit depuis zéro (le simulateur, les deux yeux vérifiés), les deux exemples, et R3D chargé
avec le kit NKXR de la même livraison.

## 9. Sous Linux (x86_64)

**Limite, dite d'abord : ce kit Linux a été essayé sur les machines Ubuntu 22.04 et 24.04 de GitHub (écran virtuel,
OpenGL logiciel de Mesa), pas encore sur le poste d'un apprenant avec une vraie carte graphique. Sous Linux, la VR
tourne en simulateur, sans casque.** Si quelque chose ne marche pas chez toi, envoie le journal à ton formateur avec
le numéro du kit ({VERSION}).

**L'archive** : `R3D-{VERSION}-linux-x86_64-...zip` (une seule pour Linux). Il faut un Linux 64 bits pour PC
(x86_64) avec la glibc 2.35 ou plus : Ubuntu 22.04 ou plus récent, Linux Mint 21, Debian 12, Fedora 36... Seul
Ubuntu a été essayé. Décompresse-la (clic droit, « Extraire ici », ou `unzip` dans un terminal) : elle contient un
dossier `R3D`.

**Les paquets du système**, une fois, dans un terminal (Ubuntu, Debian, Mint) :

```text
sudo apt update
sudo apt install clang python3 git unzip libx11-dev libxrandr-dev libxext-dev libgl1-mesa-dev libasound2-dev
```

`clang` compile ton projet (gcc convient aussi, voir plus bas) ; les paquets `-dev` donnent à l'éditeur de liens
les bibliothèques du système que le kit utilise : X11 (la fenêtre), OpenGL (le dessin) et ALSA (le son). Sur
Fedora (non essayé) : `sudo dnf install clang python3 git unzip libX11-devel libXrandr-devel libXext-devel
mesa-libGL-devel alsa-lib-devel`.

**Jenga 2.12.1 ou plus**, une fois :

```text
git clone --branch v2.12.1 https://github.com/Rihen-Universe/Jenga ~/Jenga
echo 'export PYTHONPATH=~/Jenga' >> ~/.bashrc
echo 'alias jenga="python3 -m Jenga"' >> ~/.bashrc
```

Ferme le terminal et ouvre-en un autre : la commande `jenga` existe (c'est `python3 -m Jenga`).

**Le dossier du kit** : comme sous Windows (sections 1 et 2), le dossier `R3D` dans `MonProjet/Kits/`, ou une fois
pour tous tes projets dans `~/.jenga/kits/` (ton dossier personnel, puis `.jenga/kits`, un dossier caché). Le
`MonProjet.jenga` de la section 2 ne change pas.

**Construire et lancer** (le projet de la section 4, ou les exemples de la section 3), dans un terminal ouvert dans
le dossier du projet :

```text
jenga build
jenga run
```

L'exécutable est aussi dans `Build/Bin/` : lance-le depuis le dossier du projet (`./Build/Bin/...`), le kit pose
ses nuanceurs à côté de lui.

**gcc au lieu de clang** : si tu n'as installé que `g++` (`sudo apt install g++`), Jenga le prend tout seul. Si tu
as les deux et veux gcc : `jenga build --toolchain host-gcc`. Les bibliothèques du kit viennent de clang, avec la
libstdc++ du système : gcc les lie.

**L'API graphique** : OpenGL (le pilote de ta carte, ou Mesa), puis le rendu logiciel ; Vulkan n'est pas dans ce
kit. Pour essayer le rendu logiciel, avant `jenga run` : `export NK_GFX_BACKEND=software`. Il est simplifié : des
faces unies, sans lissage des bords ni ombres. La fenêtre est une fenêtre X11 : sur un bureau Wayland (Ubuntu
récent), elle s'ouvre par XWayland, sans rien régler.

**Sans carte graphique sous Ubuntu 22.04** (l'OpenGL logiciel de Mesa 23.2, « llvmpipe »), le projet 3D se bloque
à sa troisième image : pose `export NK_GFX_BACKEND=software`. Sous Ubuntu 24.04, l'OpenGL logiciel de Mesa le
dessine. Avec une vraie carte graphique et son pilote, ce cas ne te concerne pas.

**La VR** (exemple `MonProjetVR`) : le simulateur de NKXR, la tête virtuelle, sans casque. `NK_XR_BACKEND=openxr`
(un vrai casque) est refusé sous Linux avec le message « Backend OpenXR non porté sur cette plateforme » : le
programme le dit et s'arrête proprement (code 2).

Ce qui a été essayé sur les machines Ubuntu 22.04 et 24.04 de GitHub, avec ce kit seul, les paquets ci-dessus et le
Jenga publié, dans un dossier `Élève Test/Documents/Cours Linux` (espaces et accents) : un projet 3D écrit depuis
zéro (construit par clang et par gcc, lancé en OpenGL et en rendu logiciel, son image vérifiée ; sous 22.04, en
rendu logiciel seulement, voir plus haut), un projet VR écrit depuis zéro (le simulateur,
les deux yeux vérifiés), les deux exemples, et R3D chargé avec le kit NKXR de la même livraison.
