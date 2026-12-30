---
fichier: NkPlanStructure.h
module: NKPlan
---
# NkPlanStructure.h : le modèle de structure tiré du plan

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech -->

## Résumé

Un modèle de structure par bâtiment (panneaux de dalle, poutres, poteaux, semelles), déduit du document sans rien y
écrire, comme les murs. Le format `.nkplan` ne change pas.

**Garde-fou.** NKPlan prépare et vérifie. Pour construire, une note de calcul signée par un ingénieur structure reste
nécessaire (`NkPlanStructSafeguardText`).

## Périmètre

- Béton armé, ossature poteaux et poutres, remplissage en maçonnerie : le cas courant d'une villa.
- Pièces rectangulaires. Les formes (salle ronde ou polygonale, mur en arc, colonne, coupole, escalier tournant) ne
  sont PAS calculées : chacune est citée par son nom dans `NkPlanStructure::untreated`, jamais ignorée en silence. Les
  toits servent seulement à savoir si une toiture est une charpente ou une dalle.
- Charges verticales seulement (voir `NkPlanLoads.md`).

## La loi, pas à pas (`NkPlanBuildStructure`)

Longueurs en unités entières du plan (0,1 mm).

1. **Plans porteurs.** Le plan 0 est le sol du premier niveau (longrines, pas de dalle : dallage sur terre-plein). Le
   plan k (k >= 1) est le plancher du niveau k, porté par le niveau k-1. Le dernier plan est la toiture.
2. **Panneaux** du plan k : les rectangles des pièces du niveau k (plancher, usage = type de la pièce) ; puis ce qui
   reste des pièces FERMÉES du niveau k-1 une fois retirées les pièces du niveau k (toiture). Sous une forme « toit »,
   c'est une charpente (pas de dalle) ; sinon une dalle de toiture-terrasse. Une pièce ouverte (terrasse) n'a pas de
   toiture.
3. **Cage d'escalier.** Un panneau qui recouvre une pièce « escalier » du niveau du dessous porte en plus le poids de
   la volée, sur la surface recouverte (`flightQuarters`).
4. **Axes.** Les x et les y distincts des bords des panneaux et des murs : A, B, C... (x croissant), 1, 2, 3... (y).
5. **Lignes de poutres** du plan k : les bords de ses panneaux et les murs du niveau k, réunis par ligne. Au plan 0 :
   les murs du premier niveau (longrines).
6. **Noeuds** : les bouts de ligne et tous les croisements. **Travées** : chaque ligne coupée à ses noeuds ; une travée
   est une poutre entre deux noeuds voisins, nommée par ses axes (« B2-C2 »).
7. **Poteaux** : sous chaque noeud d'un plan k >= 1, un poteau dans le niveau k-1 (« P-B2 »). Un poteau qui n'arrive
   sur aucune poutre du plan du dessous continue jusqu'au sol : c'est un poteau de continuité, cité dans `remarks`.
8. **Semelles** : une semelle isolée sous chaque noeud du plan 0 (« S-B2 »).

## Limites dites

Un mur sous le milieu d'un panneau ne le porte pas ; une poutre ne repose jamais sur une autre poutre (un poteau à
chaque croisement) ; pas de voile ; les hauteurs de mur particulières sont ignorées.

## Contre-épreuves

`NkPlanStructActiveMutation` lit `NK_PLAN_STRUCTURE_MUTATION` une fois (nom français de la mutation, voir
`NkPlanStructMutation`). Quatorze mutations, chacune rend `NKPlanStructureBanc` rouge
(`Kernel/Runtime/NKPlan/banc/structure_counter_tests.sh`). Aucune en usage normal.

## Exemple

```cpp fragment
NkPlanStructure structure;
if (NkPlanBuildStructure(doc, doc.buildings[0], structure)) {
    // structure.beams[i].name, structure.columns[i].name, structure.footings[i].name
}
```
