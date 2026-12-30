---
fichier: NkPlanLoads.h
module: NKPlan
---
# NkPlanLoads.h : la descente de charges

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech -->

## Résumé

Les charges permanentes G et d'exploitation Q de chaque panneau vont à ses poutres, des poutres aux poteaux, des
poteaux aux semelles ; combinaisons ELS (G + Q) et ELU (1,35 G + 1,5 Q). Forces en newtons (double précision, sommées
dans un ordre fixe) ; les longueurs restent entières.

**Garde-fou.** NKPlan prépare et vérifie. Pour construire, une note de calcul signée par un ingénieur structure reste
nécessaire. Chaque page de la note imprimée porte cette phrase, suivie de « Valeurs par défaut, à faire vérifier par
un ingénieur. », en tête et en pied.

**Hors périmètre.** Ni vent, ni séisme, ni dégression des charges d'exploitation, ni majoration de continuité, ni
dimensionnement (sections, armatures, flèches).

## Les réglages (`NkPlanReadLoadSettings`)

Chaque réglage se lit dans une ligne `regle <nom> <nombre>` du plan (kN et mètres), sinon il prend sa valeur par
défaut. La note écrit la source de chaque valeur (« plan » ou « défaut »).

| Règle | Défaut | Ce que c'est |
|---|---|---|
| `beton_poids` | 25 kN/m3 | béton armé |
| `maconnerie_poids` | 13,5 kN/m3 | blocs creux de béton |
| `enduit_poids` | 0,54 kN/m2 | deux faces d'enduit de 1,5 cm |
| `dalle_ep` | 0,15 m | épaisseur des dalles |
| `sol_revetement` | 1,0 kN/m2 | chape et carrelage |
| `cloisons_reparties` | 0 kN/m2 | 0 : les cloisons du plan sont déjà comptées mur par mur |
| `toiture_revetement` | 1,5 kN/m2 | étanchéité, forme de pente, protection |
| `charpente_poids` | 1,0 kN/m2 | charpente, couverture et plafond, en projection |
| `volee_poids` | 6,0 kN/m2 | volée d'escalier, en projection |
| `poutre_largeur` | 0,20 m | largeur des poutres |
| `poutre_elancement` | 10 | hauteur de poutre = portée / 10, arrondie aux 5 cm du dessus, 0,20 m au moins |
| `portee_max` | 6,0 m | au-delà, la travée est signalée « grande portée » (30/12/2026) |
| `poteau_cote` | 0,20 m | côté des poteaux carrés |
| `dalle_alpha` | 0,40 | en dessous de ce rapport lx/ly, la dalle porte dans un seul sens |
| `elu_g`, `elu_q` | 1,35 et 1,5 | combinaison fondamentale ELU |
| `charge_<type>` | voir ci-dessous | charge d'exploitation d'un type de pièce, kN/m2 |

Charges d'exploitation par défaut (famille NF P 06-001, à faire vérifier) : logement 1,5 (séjour, chambre, cuisine,
eau, wc, dressing, bureau, magasin, circ, tech) ; escalier 2,5 ; balcon 3,5 ; terrasse, loggia, porche 1,5 ; garage
2,5 ; commerce 5,0 ; toiture inaccessible 1,0 ; charpente 1,0. Un type inconnu prend 1,5 et figure dans les remarques.

## La loi, pas à pas (`NkPlanLoadTakedown`)

1. **Panneau** : G = surface x (béton x dalle_ep + revêtement + cloisons), Q = surface x charge du type. Charpente :
   G = surface x charpente_poids, sans dalle. Surface entre axes.
2. **Panneau vers ses quatre bords.** Si lx / ly >= dalle_alpha : lignes à 45 degrés ; chaque petit bord reçoit un
   triangle (p x lx² / 4), chaque grand bord un trapèze (p x (lx x ly / 2 - lx² / 4)). Sinon chaque grand bord reçoit
   la moitié, en charge uniforme. La forme de la charge le long du bord est gardée.
3. **Bord vers les travées.** La charge linéaire est intégrée sur chaque travée recouverte : la force et son moment
   par rapport au début, d'où les deux réactions d'une poutre sur deux appuis.
4. **Murs** : (maçonnerie x épaisseur + enduit) x hauteur du niveau, sur les travées sous le mur ; les ouvertures ne
   sont pas déduites (du côté de la sécurité).
5. **Poids propres.** Travée : béton x largeur x retombée x portée (retombée = hauteur - dalle_ep ; la hauteur
   entière pour une longrine). Poteau : béton x côté² x hauteur du niveau.
6. **Grandes portées.** Une travée plus longue que `portee_max` est marquée (`NkPlanBeamLoad::longSpan`) et citée
   dans les remarques, avec son nom et sa portée ; la note dit une fois, sous le tableau des travées : « Prévoir un
   appui intermédiaire ou la faire calculer par l'ingénieur. ». Une portée égale au seuil n'est pas citée. Le calcul
   continue : la remarque ne change aucune charge.
7. **Noeuds, poteaux, semelles** : chaque noeud reçoit les réactions de ses travées ; le poteau porte le noeud, son
   poids et tout ce qui vient du dessus ; la semelle reçoit le pied du poteau et le noeud de longrines.
8. **Équilibre** : `footingSum` égale `applied`, en G et en Q.

## Les sorties

- `NkPlanLoadReportText` : le relevé à largeur fixe, en newtons entiers (lignes AXE, PANNEAU, TRAVEE, POTEAU, SEMELLE,
  TOTAL, NON_TRAITE, REMARQUE, GARDE), pour les bancs et la comparaison avec un calcul fait ailleurs.
- `NkPlanLoadReportHtml` : la note de descente de charges à imprimer (A4), une section par bâtiment : hypothèses et
  sources, panneaux, travées (une grande portée est sur fond rouge, avec sa légende), poteaux, semelles, remarques,
  « non traité ». La ligne d'en-tête de chaque tableau se répète en haut de page quand le tableau est coupé.

## Le banc

`NKPlanStructureBanc` (`Kernel/Runtime/NKPlan/banc/structure_main.cpp`) : cas d'école E1 à E15 (poutre sur deux
appuis, dalle carrée, trapèze et triangle, surfaces d'influence, équilibre, combinaisons, continuité, toiture,
escalier, réglages, formes citées, garde-fou, exemple comparé au témoin, grandes portées, en-têtes répétés) ;
quatorze contre-épreuves. Le témoin
`banc/structure_witness.py` refait le calcul de l'exemple en fractions exactes, sans lire le C++ ; le banc lit sa
propre copie de l'exemple (`banc/structure_example.nkplan`, empreinte vérifiée par le script).

```bash
jenga build --target NKPlanStructureBanc --config Release
Build/Bin/Release-Windows/NKPlan/NKPlanStructureBanc.exe
bash Kernel/Runtime/NKPlan/banc/structure_counter_tests.sh Release
Build/Bin/Release-Windows/NKPlan/NKPlanStructureBanc.exe --note Applications/NKPlan/exemples/maison_exemple.nkplan note.html
```
