---
titre: Archviz, caler une maquette sur une image
resume: Retrouver la caméra d'une image de référence, poser les objets là où l'image les montre, puis juger le rendu contre l'image par un critère chiffré qui peut échouer.
ordre: 40
cles: archviz camera calage photo rendu critere empreinte chanfrein contre-epreuve
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Quand un client donne des images (photos ou images de synthèse) et demande « la même chose, dans le moindre détail », la maquette se construit en trois temps : retrouver la caméra de chaque image, poser chaque objet à la place où l'image le montre, puis comparer le rendu à l'image avec des chiffres. Les outils sont des scripts Python sans dépendance autre que Pillow ; ils vivent avec le chantier (premier chantier : la cour à piscine des photos du 30/11/2026).

## 1. Retrouver la caméra

`cameras.py` ajuste la position, le cap, la focale et le point principal vertical d'une caméra à des points repérés sur l'image (coins du bassin, échelle, déversoir) dont les cotes viennent du plan. C'est un ajustement de faisceaux (Levenberg-Marquardt) écrit à la main ; il rend l'erreur de reprojection moyenne et maximale et la covariance de chaque paramètre.

Une image de synthèse n'a souvent pas UNE perspective : chaque objet est dessiné sous son propre œil. Laisser les cotes libres donne alors des dimensions absurdes. On fixe les cotes du plan, on cale la caméra dessus, et l'on écrit, objet par objet, l'écart qui reste.

## 2. Poser les objets là où l'image les montre

Ce qui n'a pas de cote au plan (tables, chaises, parasols, massifs) est posé par l'image :

- **par rayon** : le pixel du pied d'un objet, relevé sur l'image, est relancé par la caméra jusqu'au sol ;
- **par recherche en grille** : l'objet entier est projeté, et sa position est cherchée (pas de 10 cm, puis de 2 cm) pour que sa boîte projetée tombe sur la boîte relevée sur l'image. On cale l'**empreinte** (le milieu du bas de la boîte, les pieds au sol), pas la taille : les objets gardent leurs dimensions réelles.

## 3. Le critère photo | rendu

`critere.py <racine> <vue> <photo> <zones.json> [--rendu <rendu recadré>] [--geo <dossier>]` mesure :

| Mesure | Comment | Seuil |
|---|---|---|
| Placement | écart d'empreinte entre la boîte projetée de la maquette et la boîte de l'image | 12 px pour ce qui est posé d'après l'image, la précision de la caméra pour ce qui est posé par le plan |
| Échelle | hauteur projetée / hauteur sur l'image | écrite, hors verdict |
| Arêtes | distance de chanfrein symétrique entre les arêtes de l'image et celles du rendu, dans la boîte de chaque objet | par vue |
| Couleur | Delta E 1976 entre les moyennes de zones repérées | par vue |
| Eau | recouvrement (IoU) des masques turquoise | par vue |

Le verdict est VERT si chaque mesure est sous son seuil, ROUGE sinon, avec la liste des objets fautifs. Une mesure peut être marquée « diagnostic » : écrite, hors verdict, avec sa raison (par exemple un plateau de table que l'image montre sous un autre œil que le reste).

## 4. La contre-épreuve

Un critère qui ne peut pas échouer ne prouve rien. Le générateur de la maquette accepte une mutation (`chaise20` : une chaise éloignée de 20 cm de sa table) écrite à côté du modèle nominal ; le critère passé sur la mutation doit rougir. Sur la vue A de la cour : 3,4 px en nominal, 30,1 px muté, verdict ROUGE.
