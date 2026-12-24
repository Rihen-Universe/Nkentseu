---
classe: NkXrSwapchain
---
# NkXrSwapchain

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

La file d'images d'un œil, avec la discipline Acquire, rendre, Release, puis soumettre en couche.

## Description

La swapchain XR : la file d'images d'UN œil, avec la discipline Acquire → rendre → Release → soumettre en couche.

### Caractéristiques

- À l'étage 0 (simulateur), les images GPU appartiennent à l'application (cibles offscreen NKRenderer) : la swapchain ne porte que des handles OPAQUES (uint64) posés par l'app. Ce n'est pas un trou dans le design, c'est le design : à l'étage 2 c'est le runtime OpenXR qui FOURNIT les images, et ce qui doit être en place côté application d'ici là, c'est précisément la discipline d'acquisition, elle, est déjà réelle ici (double Acquire refusé, Release exigé avant soumission).
- Zéro allocation : tableau d'images à taille fixe. Quatre suffisent, les runtimes réels en donnent 2 ou 3.
