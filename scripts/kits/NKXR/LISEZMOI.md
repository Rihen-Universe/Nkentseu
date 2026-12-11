# Kit NKXR {VERSION} : la réalité virtuelle et augmentée de Nkentseu

Pour Windows x86_64, compilé par clang 18 et libc++ (le compilateur de NKCode, llvm-mingw), en Debug et en Release.
NKXR ouvre une session XR, donne la pose de la tête et de chaque œil, et soumet les images au casque. Sans casque,
il démarre en mode **simulateur** (une tête virtuelle) : tout se construit et se lance sur un ordinateur ordinaire.

## Ce kit, ou le kit R3D ?

- **Vous dessinez avec NKRenderer** (les cours de rendu 3D) : prenez le **kit R3D**. Il contient NKXR depuis sa
  version 1.1.0, avec un exemple `MonProjetVR`. N'ajoutez pas ce kit-ci.
- **Vous dessinez vous-même avec NKRHI, ou sans rendu** : ce kit suffit (NKXR et ses dépendances, jusqu'à NKWindow).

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

Posez le dossier `NKXR` dans le dossier `Kits` de votre projet (`MonProjet/Kits/NKXR/NKXR.jenga`), ou une fois
pour tous vos projets dans `%LOCALAPPDATA%\Jenga\kits\`. Puis, dans `MonProjet.jenga` :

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

N'écrivez pas `dependson(["NKCore"])` : les modules sont les bibliothèques du kit, `usenkxr()` les lie.

## Variables utiles

- `NK_XR_BACKEND=openxr` : un vrai casque par OpenXR (sinon, le simulateur).
- `NK_XR_SIM_POSE="lacet,tangage,x,y,z"` : fige la tête du simulateur.
- `NK_GFX_BACKEND` (vulkan, opengl, dx11, dx12) et `NK_GPU` (nvidia, amd, intel, dediee, integree, ou un numéro) :
  l'API et la carte graphique.

## « Introuvable » : que faire

`loadkit: kit 'NKXR' introuvable` : Jenga écrit chaque dossier fouillé. Vérifiez que l'un d'eux contient
`NKXR/NKXR.jenga` (et pas `NKXR/NKXR/NKXR.jenga`), ou donnez le chemin : `loadkit("C:/Cours/Kits/NKXR")`.

## Ce que le kit demande

Le compilateur de NKCode (clang 18, libc++) ou llvm-mingw 18, et Jenga 2.12.0 ou plus : celui de NKCode 1.7.2.
