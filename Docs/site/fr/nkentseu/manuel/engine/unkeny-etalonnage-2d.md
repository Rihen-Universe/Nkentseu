---
titre: Unkeny : l'étalonnage 2D d'une scène (contraste, saturation, courbe de tons)
resume: Chaque scène peut porter son étalonnage, un réglage de contraste, de saturation et de courbe de tons. Il se règle dans l'onglet Monde, sous l'Éclairage. Il est calculé par le processeur, donc la même image sort sur tous les dorsaux, dans le viseur comme dans le jeu exporté. Une scène sans étalonnage garde exactement son image.
ordre: 56
menu: Étalonnage 2D
rubrique: rendu
cles: unkeny étalonnage 2d contraste saturation courbe de tons aces reinhard neutre couleur ambiance style scène monde grading color grading tone mapping
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
  Raison : un schéma ou une ancienne capture en tête de page, remplacés par les figures de cette page.
-->

## Donner une ambiance à toute la scène

Cette page t'apprend à changer les couleurs de toute ta scène d'un coup. C'est l'**étalonnage** (un réglage des couleurs de l'image entière).

**Pas 1.** Ouvre l'onglet **Monde** des **Détails** (le panneau de droite). Trouve la carte **Étalonnage 2D (facultatif)**. Replie les cartes du dessus si elle est trop bas.

**Pas 2.** Coche **Activer l'étalonnage**. Trois réglages apparaissent.

**Pas 3.** Choisis la **Courbe de tons** (la façon de répartir les clairs et les sombres). **ACES (film)** donne une image de cinéma.

![Avant et après : la courbe de tons passe de Aucune à ACES (film).](images/unkeny-etalonnage-2d-p1-courbe.webp)

**Pas 4.** Monte le **Contraste**. Au-dessus de 1, l'image est plus dure. Voici 1,70.

![Avant et après : le contraste passe de 1,00 à 1,70.](images/unkeny-etalonnage-2d-p2-contraste.webp)

**Pas 5.** Baisse la **Saturation**. À 0, l'image est en gris. Au-dessus de 1, les couleurs sont plus vives.

![Avant et après : la saturation passe de 1,00 à 0,00.](images/unkeny-etalonnage-2d-p3-saturation.webp)

## Bon à savoir

Chaque réglage se défait avec Ctrl+Z. L'étalonnage appartient à la scène : deux niveaux peuvent avoir deux ambiances.

## Pour aller plus loin

**À quoi ça sert**
Tu as fini un niveau et tu veux lui donner une ambiance : plus de contraste pour une grotte, des couleurs plus
vives pour une plage, une image plus douce pour un écran titre. Tu ne retouches pas chaque sprite : tu règles
l'**étalonnage** de la scène, une seule fois, et toute la scène change.

L'étalonnage appartient à la **scène**. Deux niveaux d'un même jeu peuvent donc avoir deux ambiances.

**Où le régler**
1. Ouvre ta scène, puis l'onglet **Monde** du panneau des Détails.
2. Sous la carte de l'Éclairage, trouve la carte **Étalonnage 2D (facultatif)**.
3. Coche **Activer l'étalonnage**. Trois réglages apparaissent :
   - **Courbe de tons** : **Aucune** (par défaut), **ACES (film)**, **Neutre** ou **Reinhard**. La courbe
     redistribue les clairs et les sombres ; « Aucune » laisse les tons tels quels.
   - **Contraste** : de 0,5 à 2. À 1, rien ne change ; au-dessus, l'image est plus dure ; en dessous, plus douce.
   - **Saturation** : de 0 à 2. À 1, rien ne change ; à 0, l'image est en gris ; au-dessus de 1, plus vive.

Case décochée, la carte affiche « Éteint : la scène se dessine telle quelle. »

Chaque changement se défait par **Ctrl+Z**, comme ceux de la carte Éclairage : l'étalonnage fait partie de la
photo de la scène que garde la pile d'annulation.

**Ce que tu peux attendre**
- **La même image partout.** L'étalonnage est calculé par le processeur, avant l'envoi à la carte graphique. Le
  viseur de l'éditeur et le jeu exporté (UnkenyPlayer) passent par le même dessin de la partie : ils rendent la
  même image, quel que soit le dorsal graphique (OpenGL, Vulkan, DirectX, logiciel).
- **Rien ne change sans toi.** Une scène qui garde le réglage d'usine (éteint, Aucune, 1 et 1) s'enregistre
  **sans** la clé `etalonnage` : son fichier reste celui d'avant, et son image reste la même, au pixel près.
  Éteint, l'étalonnage ne touche pas l'image, même si tu as changé un réglage avant de le décocher.
- **La courbe dans le fichier** est un nombre : 0 pour ACES, 1 pour Neutre, 2 pour Reinhard, 3 pour Aucune.
  Sans ce nombre, le moteur prend Aucune.
- **Ce qui est étalonné** : la scène et ses effets éclairés (formes, sprites, corps mous, fumée). La carte de
  lumière et les effets émissifs (le feu) viennent **après** : ta lumière garde sa couleur.

**Les limites, et ce qu'elles coûtent**
Un sprite teinté (une image multipliée par une couleur) ne peut pas être étalonné en corrigeant seulement sa
couleur : le résultat serait approché. Unkeny calcule donc des **variantes** étalonnées de l'image, gardées en
cache et recalculées seulement quand le réglage ou la teinte change.

- **8 teintes par image** se traitent sans coût particulier ; jusqu'à **64 variantes** par image au plus.
- Budget mémoire : au plus **64 Mio** de variantes par image source et **256 Mio** pour toute la scène.
- Au-delà de ces plafonds, ou pour un maillage texturé aux couleurs différentes par sommet, les commandes
  concernées sont **rastérisées exactement par le processeur** : l'image reste juste, le calcul est plus lent.
  Le résultat est gardé en cache tant que les sommets ne bougent pas.
- Une **teinte animée** recalcule sa variante à chaque image : c'est le prix d'une couleur qui change.

Ordre de grandeur mesuré (Release, le niveau 4 de UKBlob, le plus chargé, viseur 1280 x 720, contraste 1,2 et
saturation 1,2) : **0,76 ms** de plus par image en régime établi. Sans le cache, le même niveau coûterait plus de
170 ms par image : le cache est ce qui rend l'étalonnage utilisable en jeu.

**Voir aussi**
- La page « Unkeny : les cartes de normales des sprites et la lumière 2D ».
- La page des scènes d'Unkeny.

