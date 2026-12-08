---
titre: Unkeny : les icônes des composants
resume: Un seul endroit choisit l'icône d'un type de composant (les Détails, le menu « + Ajouter » et l'Outliner la reçoivent de lui), avec un jeu d'icônes interchangeable. Le défaut est le choix de Rodolf : la famille D pour l'interface, la famille A pour le Contenu, lues depuis les SVG ; le jeu d'avant et les tracés « rihen1 » restent derrière une variable.
ordre: 49
menu: Icônes des composants
rubrique: scene
cles: unkeny éditeur icônes composants détails outliner menu ajouter jeu d'icônes rihen1 nk_unkeny_icones nkediteuricones famille couleur 16 px
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Un seul module choisit l'icône d'un composant ; les Détails, le menu « + Ajouter » et l'Outliner reçoivent la même.](images/unkeny-icones-composants.svg)
  Raison : un schéma en tête de page, qui ne montre pas l'interface.
-->

## Reconnaître un composant à son icône

Cette page t'apprend à lire les petites images, les **icônes**, de l'éditeur. Chaque **composant** (une brique de réglages collée sur un objet) a la sienne, et elle est la même partout.

Tu la retrouves à trois endroits.

**Endroit 1.** Dans le menu **Ajouter** des **Détails** (le panneau de droite), chaque ligne a l'icône de son composant.

![Le menu Ajouter : l'icône de chaque composant (Sprite, Lumière, Corps rigide, Son, Rendu...) est encadrée.](images/unkeny-icones-composants-p1-menu.webp)

**Endroit 2.** Dans l'**Outliner** (la liste des objets de la scène), chaque objet porte l'icône de son composant principal. Un objet nu a un cube.

![L'Outliner : l'icône de chaque objet (Scène, De, Mur, Capsule) est encadrée.](images/unkeny-icones-composants-p2-outliner.webp)

**Endroit 3.** Dans les Détails, l'arbre des composants d'un objet montre une icône devant chaque composant.

![L'arbre des composants de l'objet De : Transform, Sprite et Contrôleur de personnage, chacun avec son icône encadrée.](images/unkeny-icones-composants-p3-details.webp)

Une couleur désigne une famille : le rendu, la physique, le son, l'animation, les effets, l'interface, les scripts. Une pièce de puzzle veut dire : composant du jeu, sans icône à lui.

## Pour aller plus loin

- **Un seul endroit choisit l'icône** : le module `Editeur/NkEditeurIcones.h`. `NkEditeurIconeDeCarte` sert les cartes, `NkEditeurIconeDeLibelle` les lignes du menu, `NkEditeurIconeDeEntite` l'Outliner.
- **Le jeu d'icônes** (`NkJeuIcones`) : `NK_RIHEN_AD` par défaut (famille D, un trait, lue dans des SVG de `Applications/UnkenyEditor/data/icones/D/`), `NK_AVANT` avec `NK_UNKENY_ICONES=avant`, `NK_RIHEN1` avec `NK_UNKENY_ICONES=rihen1`.
- **Le choix de Rodolf**, le 02/12/2026 : la famille A (la bande de couleur) pour le Contenu, la famille D (le trait) pour l'interface.
- **Peindre une icône** par son nom : `NkEditeurDessinerIconeInterface(dl, "menu_annuler", case)`.
- **Lire une livraison** telle quelle : `NK_UNKENY_ICONES_DOSSIER=<svg_final>`.
