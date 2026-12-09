---
titre: Unkeny : les tags et les calques
resume: Plusieurs tags et un calque par entité, comme Unity. Les noms se règlent dans le projet (64 tags, 32 calques et la matrice de collision) ; scènes et prefabs les gardent par nom. Détails, Outliner, scripts (C++, Lua, C#, Blueprint) et physique.
ordre: 52
menu: Tags et calques
rubrique: scene
cles: unkeny tag tags étiquette calque calques layer layers couche masque layermask matrice collision filtre outliner détails findbytag findwithtag hastag comparetag addtag removetag getlayer setlayer raycast rayon physique déclencheur prefab renommer
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Une entité porte plusieurs tags et un seul calque ; la matrice de collision dit quels calques se touchent.](images/unkeny-tags-et-calques.svg)
  Raison : un schéma en tête de page, qui ne montre pas l'interface.
-->

## Étiqueter et classer tes objets

Cette page t'apprend à donner des **tags** (des étiquettes) et un **calque** (un tiroir) à un objet. Un tag sert à retrouver des objets : « tous les ennemis ». Un calque sert à filtrer : qui peut toucher qui, et ce que voit un rayon.

Un objet a autant de tags que tu veux, mais un seul calque.

**Pas 1.** Choisis l'objet dans l'**Outliner** (la liste des objets de la scène). Dans les **Détails** (le panneau de droite), la rangée **Tags** est sous son nom.

**Pas 2.** Clique sur **+** et tape un nom. Si le tag n'existe pas encore, clique sur « Créer le tag ».

![La rangée Tags, avec sa liste ouverte : on a tapé « Ennemi », et la ligne « Créer le tag » est proposée.](images/unkeny-tags-et-calques-p1-tags.webp)

**Pas 3.** Pour le calque, ouvre la liste **Calque** et choisis-en un.

![La liste Calque ouverte : Défaut, Ignorer les rayons, Eau et Interface.](images/unkeny-tags-et-calques-p2-calque.webp)

Chaque geste s'annule avec Ctrl+Z.

## Régler les noms du projet

Clique sur **Fenêtre**, puis sur **Réglages du projet : tags et calques**. Tu y ajoutes des tags (64 au plus) et tu nommes des calques (32 places).

![La fenêtre des réglages : le champ « Nouveau tag » et le bouton « Ajouter le tag » sont encadrés.](images/unkeny-tags-et-calques-p3-reglages.webp)

Plus bas, la **matrice de collision** (un tableau de cases) dit quels calques se touchent. Une case vide : ces deux calques se traversent.

## Les utiliser dans un script

- Trouver : `FindByTag("Ennemi")` rend le premier objet qui porte ce tag.
- Reconnaître : `HasTag(objet, "Boss")` dit s'il porte ce tag.
- Changer de calque : `SetLayer(objet, "Eau")`.
- Passer devant ou derrière : `SetSortingOrder(objet, 3)`. C'est l'**ordre de dessin** (la plus grande couche passe devant), pas le calque : `SetLayer(objet, 13)` ne change pas l'ordre de dessin, il refuse un nombre. `GetSortingOrder(objet)` le relit. Sur une pièce à peau (os et peau), l'image et son maillage changent ensemble.

Une caméra ne dessine que ses calques, et une lumière n'éclaire que les siens : ces choix sont dans les Détails.

## Pour aller plus loin

- **Les noms, jamais les numéros** : une scène écrit les tags et le calque par nom, donc renommer ou réordonner ne casse rien.
- **Les prefabs** transmettent leurs tags et leur calque à leurs instances, qui peuvent les surcharger.
- **Dans les scripts** : `FindAllByTag`, `AddTag`, `RemoveTag`, `GetLayer`, `LayerMask("Sol, Eau")` et `Raycast` avec un masque, en C++, Lua, Python, C#, AngelScript et Blueprint.
- **La physique** : deux corps dont les calques ne se touchent pas se traversent ; un déclencheur ignore aussi ces calques.
- **Les rayons** voient par défaut tous les calques sauf « Ignorer les rayons ».
- **Les preuves** : `UnkenyPlayer --banc-tags`, `UnkenyEditor --banc-tags-editeur` et le banc des scripts (`--selftest`, cas a20 ; l'ordre de dessin : cas a25).
