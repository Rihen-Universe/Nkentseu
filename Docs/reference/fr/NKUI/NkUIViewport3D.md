---
classe: NkUIViewport3D
---
# NkUIViewport3D

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un viewport 3D complet en mode immédiat, dessiné avec la liste de dessin de NKUI : barre d'outils, vue 3D, liste
des objets, détails de l'objet choisi et barre d'état.

## Description

`NkUIViewport3D::Draw` découpe son rectangle en cinq zones : la barre d'outils en haut (mode du gizmo, vue,
magnétisme), la vue 3D (grille, axes, objets, gizmo, cube d'orientation, petits axes, statistiques et aide de
navigation), la liste des objets et les détails à droite, et la barre d'état en bas. L'état de la scène vit dans
`NkVP3DState`, les réglages dans `NkVP3DConfig`.

Commandes relevées dans le code :

| Geste | Effet |
| --- | --- |
| Bouton gauche tiré dans la vue (hors gizmo) | orbite de la caméra |
| Bouton droit tiré | déplacement de la caméra |
| Molette | zoom |
| F | cadre l'objet choisi |
| Pavé numérique 0, 3, 7 | vue de face, de droite, de dessus (orthographiques) |
| Pavé numérique 5 | bascule entre perspective et vue de dessus |
| G, R, S | gizmo en déplacement, rotation, échelle |
| Ctrl+Z | annule la dernière transformation (un seul niveau) |
| Suppr | supprime les objets choisis ; cette suppression ne s'annule pas |

L'ancien commentaire de l'en-tête (schéma des zones et liste des touches, qui citait le pavé 1 au lieu du 0 et une
mini-carte absente du code) est gardé dans `archives/NkUIViewport3D_ancien_entete.txt`.
