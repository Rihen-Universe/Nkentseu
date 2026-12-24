---
titre: NKUI : le viewport 3D et le gizmo
resume: NkUIViewport3D dessine un viewport 3D complet avec la liste de dessin de NKUI ; NkUIGizmo déplace, tourne et met à l'échelle. Les zones et les commandes au clavier et à la souris.
ordre: 56
cles: nkui viewport 3d gizmo grille camera orbite zoom outliner details barre outils raccourcis clavier souris
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

> NKUI est dépréciée depuis le 16/08/2026 au profit de NKGui ; cette page sert à maintenir ce qui en dépend encore.

## Le viewport 3D

`NkUIViewport3D::Draw` (`NKUI/Tools/Viewport/NkUIViewport3D.h`) découpe son rectangle en cinq zones : la barre
d'outils en haut (mode du gizmo, vue, magnétisme), la vue 3D (grille, axes, objets, gizmo, cube d'orientation, petits
axes, statistiques et aide de navigation), la liste des objets et les détails à droite, et la barre d'état en bas.
L'état de la scène vit dans `NkVP3DState`, les réglages dans `NkVP3DConfig`.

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

Les étiquettes que le viewport et le gizmo confient à `NkUIDrawList::AddText` n'apparaissent pas : cette fonction est
un bouchon (le texte passe par `NkUIFont::RenderText`).

## Le gizmo

`NkUIGizmo` (`NKUI/Tools/Gizmo/NkUIGizmo.h`) déplace, tourne ou met à l'échelle, en 2D et en 3D, et dessine la grille
de sol. La longueur des axes (`NkUIGizmoConfig::axisLength`) est fixe en pixels, quelle que soit la caméra. La grille
peut s'estomper vers l'horizon (`NkUIGridConfig::infinite`, `fadeStart`) et le sol peut être plein
(`NkUIGridConfig::solid`).

## Les anciens commentaires

L'ancien commentaire de `NkUIViewport3D.h` citait le pavé 1 au lieu du 0 pour la vue de face, et une mini-carte
absente du code ; celui de `NkUIGizmo.h` (journal des corrections de la version 3) citait `cfg.gridSolid`, devenu
`NkUIGridConfig::solid`. Ils sont recopiés tels quels ci-dessous.

```text
/*
 * NkUIViewport3D.h
 * Viewport 3D complet, à la manière des éditeurs 3D professionnels.
 *
 * Fonctionnalités :
 *  ┌─────────────────────────────────────────────────────┐
 *  │  Barre d'outils supérieure (mode transform, vue, snap, stats)
 *  │  ┌──────────────────────────────┬──────────────────┐
 *  │  │                              │                  │
 *  │  │   Viewport 3D                │   Outliner       │
 *  │  │   - Grille infinie           │   - Liste objets │
 *  │  │   - Axes XYZ                 │   - Icônes type  │
 *  │  │   - Gizmo multi-mode         │                  │
 *  │  │   - Objets 3D                ├──────────────────┤
 *  │  │   - Minimap caméra           │   Détails        │
 *  │  │                              │   - Transform    │
 *  │  │   Navigation info            │   - Couleur      │
 *  │  └──────────────────────────────┴──────────────────┘
 *  │  Barre de statut (pos, rot, scale, fps, infos)
 *  └─────────────────────────────────────────────────────┘
 *
 *  Navigation :
 *   - LMB drag   : orbite caméra
 *   - RMB drag   : pan
 *   - Molette    : zoom
 *   - F          : focus sur objet sélectionné
 *   - Numpad 1/3/7 : vues front/right/top
 *   - G/R/S       : activer mode translate/rotate/scale
 *   - Ctrl+Z     : undo (1 niveau)
 *   - Del        : supprimer objet
 */
```

```text
/*
 * NkUIGizmo.h, v3 final
 *
 * Corrections v3 :
 *  - axisLength est dans NkUIGizmoConfig UNIQUEMENT (pas dans NkUIGizmo3DDesc)
 *  - Comparaisons d'axes via constantes uint8 explicites (évite conflit NkStringView)
 *  - Grille infinie (fondu vers l'horizon, comme dans les modeleurs 3D)
 *  - Plan de sol plein ou wireframe (cfg.gridSolid)
 */
```
