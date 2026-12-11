# Kit R3D {VERSION} : NKRenderer, NKAudio et NKXR

Pour Windows x86_64, compilé par clang 18 et libc++ (le compilateur de NKCode, llvm-mingw), en Debug et en Release.
Le kit contient les en-têtes (`include/`), les bibliothèques (`lib/`), les ressources lues à l'exécution
(`Resources/NKRenderer/` : nuanceurs et tables LTC), la fonction d'usage `user3d()` (`R3D.jenga`) et deux exemples
(`Exemples/`). Aucun fichier du dépôt Nkentseu n'est nécessaire.

## Ce qui change depuis la version précédente

Version {VERSION}, à la place du kit R3D des cours du 22 octobre 2026 (sans numéro, compté 1.0.0) :

- **NKXR est dans le kit.** La réalité virtuelle se construit avec le seul kit R3D (exemple `MonProjetVR`). Un kit
  NKXR d'une AUTRE livraison chargé en plus est refusé avec un message clair : deux constructions différentes des
  mêmes modules ne se mélangent plus en silence.
- **Les tables LTC sont dans le kit** (`Resources/NKRenderer/LUT`). Le message « Table LTC absente ou invalide ...
  (0 octets) » venait de leur absence. Le moteur dit maintenant « introuvable » pour un fichier absent.
- **La fenêtre noire est corrigée** (cours « Ma salle », étapes 3 et 5). Le dessin à plat (`GetRender2D()`) n'avait
  de projection que si le programme appelait `Begin(cmd, largeur, hauteur)`, ce que rien ne disait : tout le 2D
  disparaissait et la fenêtre ne montrait que sa couleur de fond, sur toutes les API (la capture hors écran, elle,
  était juste). Le moteur pose maintenant la projection de la fenêtre à chaque image ; un `Begin()` explicite garde
  la main (caméra 2D). Votre code ne change pas.
- **Choisir la carte graphique** : la variable `NK_GPU` (section 6). Le journal Vulkan dit la carte retenue.
- **Le numéro du kit se voit** : Jenga écrit `[kit R3D {VERSION}] charge depuis <dossier>` au chargement.
- **Deux exemples prêts à construire** : `Exemples/MonProjetR3D` (3D) et `Exemples/MonProjetVR` (NKXR avec NKRenderer).

## 1. Où décompresser

Décompressez l'archive : elle contient un dossier `R3D`. Posez ce dossier dans le dossier `Kits` de votre projet :

```text
MonProjet/
    MonProjet.jenga
    src/main.cpp
    Kits/
        R3D/          <- le dossier du kit (il contient R3D.jenga)
```

Un chemin avec des espaces ou des accents convient (`C:\Users\Prénom Nom\Documents\Cours\MonProjet`).

Autre possibilité, pour tous vos projets à la fois : copiez le dossier `R3D` une seule fois dans
`%LOCALAPPDATA%\Jenga\kits\` (tapez ce chemin dans la barre d'adresse de l'explorateur).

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

N'écrivez **pas** `dependson(["NKCore"])` ni `include(".../NKCore.jenga")` : les modules (NKCore, NKRenderer...)
ne sont pas des projets de votre espace, ce sont les bibliothèques du kit, et `user3d()` les lie toutes. Il n'y a
pas de `nkentseu.jenga` dans le kit : c'est normal, ce fichier sert à construire le moteur, pas à l'utiliser.

## 3. Essayer les exemples

1. Copiez `R3D/Exemples/MonProjetR3D` où vous voulez (par exemple dans `Documents\Cours\`).
2. Copiez le dossier `R3D` (le kit entier) dans `MonProjetR3D/Kits/`.
3. Dans un terminal ouvert dans `MonProjetR3D` :

```text
jenga build
jenga run
```

Sous NKCode : menu Fichier, « Ouvrir un workspace (.jenga)... », choisissez `MonProjetR3D.jenga`, puis construisez
et lancez comme d'habitude (NKCode appelle le même `jenga build`). Les deux commandes ci-dessus sont la voie éprouvée.

La fenêtre montre un sol clair, un cube jaune et une sphère bleue. `MonProjetVR` se prépare de la même façon : la
fenêtre montre ce que voit chaque œil d'un casque simulé (aucun casque n'est nécessaire).

## 4. Un projet à partir de zéro

1. Créez un dossier `MonProjet`, avec un dossier `src` et un dossier `Kits`.
2. Posez le dossier `R3D` dans `Kits`.
3. Écrivez `MonProjet.jenga` comme à la section 2, et votre `src/main.cpp` (partez de celui de `MonProjetR3D`).
4. `jenga build`, puis `jenga run`.

## 5. « Introuvable » : que faire

- **`loadkit: kit 'R3D' introuvable. Endroits fouilles, dans l'ordre : ...`** : Jenga écrit chaque dossier où il a
  cherché. Vérifiez que l'un d'eux contient `R3D/R3D.jenga` (et pas `R3D/R3D/R3D.jenga` : une décompression a pu
  ajouter un dossier de trop). Ou donnez le chemin : `loadkit("C:/Cours/Kits/R3D")` (des `/`, pas des `\`).
- **`name 'user3d' is not defined`** : la ligne `loadkit("R3D")` manque, ou elle est après le projet.
- **`'NKCore/...h' file not found`** : `user3d()` manque dans le projet.
- **`depends on unknown project 'NKCore'`** : retirez `dependson(["NKCore"])` (voir la section 2).
- **`Le module NKCore vient de deux constructions differentes`** : vous chargez deux kits de livraisons
  différentes. Prenez des kits de la même livraison, ou le seul kit R3D (il contient NKXR).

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
envoyez ce journal à votre formateur, avec le numéro du kit ({VERSION}).

## 7. Ce que le kit demande

- Le compilateur de NKCode (clang 18, libc++) ou llvm-mingw 18. Un autre compilateur (MSVC, gcc de MSYS2) ne lie
  pas ces bibliothèques.
- Jenga 2.12.0 ou plus : celui de NKCode 1.7.2 (éprouvé avec ce kit).
- Le ciel physique « Prague » n'est pas dans le kit (19 Mo) : le ciel par défaut fonctionne sans lui.
