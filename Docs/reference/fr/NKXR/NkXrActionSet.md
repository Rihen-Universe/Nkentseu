---
classe: NkXrActionSet
---
# NkXrActionSet

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen -->

## Résumé

Le jeu d'actions que l'application déclare, puis attache à la session.

## Description

Les entrées XR par ACTIONS : l'application déclare des intentions (« sélectionner », « attraper », « se déplacer »), jamais des touches ni des boutons de manette. C'est le backend qui lie l'intention au matériel.

### Caractéristiques

- Le lien action → matériel passe par un USAGE sémantique (enum) et non par des chemins-chaînes façon OpenXR (« /user/hand/... ») : à l'étage 0 il n'y a rien à parser, le simulateur mappe l'enum sur souris/clavier, et l'étage 2 traduira l'enum vers les chemins des profils d'interaction, la traduction vivra dans LE backend OpenXR, pas dans les apps.
- États à la OpenXR (valeur + changé-depuis-la-dernière-sync + actif) : « changé » est ce qui distingue un front d'un niveau, et c'est ce dont un jeu a besoin pour un clic, le fournir évite à chaque app de re-bricoler sa détection de front.
