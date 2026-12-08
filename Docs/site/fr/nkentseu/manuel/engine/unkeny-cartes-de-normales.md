---
titre: Unkeny : les cartes de normales des sprites et la lumière 2D
resume: Un sprite peut porter une carte de normales. La lumière 2D l'ombre alors selon son relief, le côté tourné vers la lampe clair, le côté opposé dans l'ambiante. La carte se lie d'office quand l'image a sa voisine _normale.png, comme dans la bibliothèque de Rihen ; tu peux la changer ou la retirer. Sans carte, ou sans lumière 2D, rien ne change.
ordre: 55
menu: Normales et lumière 2D
rubrique: rendu
cles: unkeny lumière 2d éclairage normal map carte de normales relief sprite non éclairé bibliothèque normale ombrage lampe ambiante light2d normalmap
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation : une lampe passe devant deux murs de briques ; seul celui qui a une carte de normales montre son relief.](images/unkeny-cartes-de-normales-lampe.svg)
- ![La vraie vue de l'éditeur : le même mur de briques et la même lampe, sans carte à gauche, avec sa carte à droite.](images/unkeny-cartes-de-normales-capture.webp)
  Raison : un schéma ou une ancienne capture en tête de page, remplacés par les figures de cette page.
-->

## Donner du relief à un sprite

Cette page t'apprend à donner du relief à une image. Il te faut une **carte de normales** (une image qui dit de quel côté chaque point est tourné). La lampe s'en sert pour ombrer le relief.

**Pas 1.** Clique sur ton objet dans l'**Outliner** (la liste des objets de la scène). Dans les **Détails** (le panneau de droite), ouvre le bloc **Sprite**.

**Pas 2.** Choisis l'image dans **Texture**, puis sa carte dans **Carte de normales**. La carte se lie toute seule si elle porte le même nom, suivi de _normale.

**Pas 3.** Dans l'onglet **Monde**, coche **éclairage actif** (allumer la lumière de la scène). Pose ensuite une lampe avec **Placer des acteurs**.

**Pas 4.** Coche **Relief des normales**. Le côté tourné vers la lampe s'éclaire, l'autre reste sombre. Décoche la case pour revenir à l'image plate.

![Avant et après : la case Relief des normales est cochée, le mur de briques prend du relief.](images/unkeny-cartes-de-normales-p1-relief.webp)

## Bon à savoir

Un sprite sans carte se dessine comme avant. Une scène sans lumière 2D ne change pas non plus.

## Pour aller plus loin

**Pourquoi deux versions d'un même sprite**
Dans une scène **sans** lumière 2D, un sprite porte sa lumière peinte : un arbre a déjà son côté clair et son
ombre. Dans une scène **avec** lumière 2D, cette lumière peinte se battrait avec tes lampes : l'arbre serait clair
à gauche même quand la torche est à droite.

La bibliothèque de Rihen livre donc chaque élément 2D en deux versions :

| fichier | pour quoi |
|---|---|
| `arbre_cartoon_cote_1024.png` | la version **éclairée**, pour les scènes sans lumière 2D |
| `arbre_cartoon_cote_1024_non_eclaire.png` | la version **non éclairée** (couleur de base et trait, sans lumière ni ombre) |
| `arbre_cartoon_cote_1024_normale.png` | sa **carte de normales** : le relief, que la lumière 2D lit |

La carte suit la convention de la bibliothèque : **R** vers la droite, **G** vers le **haut**, **B** vers toi ;
le fond vaut (128, 128, 255), une surface tournée vers toi.

**Poser un sprite avec sa carte**
1. Glisse `arbre_cartoon_cote_1024_non_eclaire.png` du Contenu dans la scène, ou choisis-la comme texture d'un
   sprite (carte **Sprite** des Détails).
2. Si `arbre_cartoon_cote_1024_normale.png` est **à côté**, elle est liée **d'office** : la barre d'état le dit
   (« avec sa carte de normales »).
3. Allume la lumière 2D de la scène (onglet **Monde**) et pose une lampe (composant **Lumière 2D**).

La règle de la liaison d'office :

- `<nom>_non_eclaire.png` cherche `<nom>_normale.png`, puis `<nom>_non_eclaire_normale.png` ;
- `<nom>.png` cherche `<nom>_normale.png`.

Le fichier doit exister ; sinon rien n'est lié, et le sprite reste tel quel. Choisir une autre texture retire la
carte de l'ancienne image (puis lie celle de la nouvelle, s'il y en a une).

Tu peux **changer** la carte ou la **retirer** (« Aucune ») dans la carte Sprite des Détails. Chaque geste se
défait par Ctrl+Z. Le chemin de la carte est enregistré **relatif au projet**, comme celui de la texture.

**Couper le relief : la case « Relief des normales »**
Les **deux** versions d'un sprite se lient d'office à la même carte : `<nom>.png` (éclairée) comme
`<nom>_non_eclaire.png`. Sur la version éclairée, le relief s'ajoute à la lumière peinte : c'est voulu, et c'est
à toi de dire quand tu n'en veux pas.

Dans la carte **Sprite** des Détails, décoche **Relief des normales** : le sprite se dessine alors exactement comme
un sprite sans carte (au pixel près), et la carte reste liée, prête à revenir quand tu recoches. La case est
enregistrée avec la scène et se défait par Ctrl+Z ; elle est cochée par défaut.

**Ce que fait la lumière**
Pour chaque point du sprite, chaque lampe compte selon l'angle entre le relief et la direction de la lampe
(le produit **N·L**), avec sa couleur, sa portée et ses ombres, comme pour le reste de la scène :

- le côté **tourné vers la lampe** reçoit la lumière d'aujourd'hui ;
- le côté **opposé** tombe vers l'**ambiante** ;
- dans l'ambiante seule, le haut du relief reste un peu plus clair que le bas : le volume reste **lisible** même
  loin des lampes.


Une lampe ponctuelle ou un spot est vu d'une hauteur égale à **0,35 fois sa portée** ; une lumière
directionnelle vient à 45 degrés. Le miroir (échelle négative) et la rotation du sprite retournent et tournent
son relief.

**Ce qui ne change pas**
- Un sprite **sans** carte se dessine **exactement** comme avant, au pixel près.
- Une scène **sans** lumière 2D (ou en mode **voile**) ne change pas : la carte n'est pas lue.
- Il n'y a **pas de shader** : le relief est calculé par le processeur, puis posé sur le sprite. Il ne se
  recalcule que quand une lampe, une ombre ou le sprite bouge.

**Limites, dites**
- Un sprite **plié par le vent**, ou dessiné en **2.5D**, n'a pas encore de relief.
- Le relief est calculé à **192 pixels** de côté au plus : au bord de la silhouette, sa transition s'étale sur
  un pixel de relief.
- Une échelle non uniforme ne courbe pas les normales ; seul son signe (le miroir) les retourne.

