---
classe: NkXrOpenXRBackend
---
# NkXrOpenXRBackend

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

Le backend des vrais casques (Quest, Pico, runtimes PC), par le protocole OpenXR chargé à l'exécution.

## Description

Le backend n°2 de NKXR : les VRAIS casques, via le protocole OpenXR (Quest, Pico, runtimes PC). Étape 2a livrée ici : chargement DYNAMIQUE, négociation, instance, système, tailles recommandées, le « bonjour » au casque. Étape 2b (liaison Vulkan : session, swapchains, boucle de frame) viendra ensuite ; chaque appel non couvert le DIT au journal au lieu de faire semblant.

### Caractéristiques

- AUCUN link statique : le loader (openxr_loader.dll / libopenxr_loader.so de Meta sur Quest) est chargé à l'exécution, le pattern XInput du moteur, qui évite qu'une DLL absente empêche l'exe de DÉMARRER.
- À défaut de loader, sur Windows, DÉCOUVERTE DIRECTE du runtime actif (registre Khronos → manifeste json → bibliothèque → négociation) : code Nkentseu, ce qui permet de tester sans expédier de loader.
- Ce header n'expose AUCUN type OpenXR : l'état vit dans un struct opaque alloué par le .cpp, les consommateurs de NKXR ne voient jamais l'API C d'OpenXR, c'est la frontière promise par la mission.

### Crochets d'environnement

NK_XR_OPENXR_LOADER=<chemin>   bibliothèque loader à charger en priorité
