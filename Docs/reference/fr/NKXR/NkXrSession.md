---
classe: NkXrSession
---
# NkXrSession

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

La session XR, le point d'entrée unique de l'application : cycle de vie, boucle de frame, espaces, swapchains et actions passent par elle.

## Description

La session XR : le point d'entrée unique de l'application. Cycle de vie, boucle de frame (WaitFrame → BeginFrame → LocateViews → rendu → EndFrame), espaces, swapchains, actions, tout passe par elle.

### Caractéristiques

- Enveloppe mince et VIGILANTE autour du backend : c'est ici que les transitions d'état illégales et les frames mal imbriquées sont refusées ET DITES (journal), pour que la démo se comporte déjà comme l'exigera un runtime de casque, qui, lui, sanctionnera en silence.
- Possède les swapchains (création/destruction par NKMemory) ; le backend, lui, ne possède que le tracking et le matériel.
