# NKPlan

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Des plans de bâtiments décrits en données : un fichier texte `.nkplan` (une instruction par ligne, lisible
par un humain et par une IA) dit les pièces, les portes, les fenêtres, les formes et les règles ; tout le reste en
sort. NKPlan lit et réécrit ce texte sans perte (`NkPlanRead`, `NkPlanWrite`, `NkPlanEqual`), déduit les murs des
pièces et calcule les surfaces nettes en entiers (`NkPlanWalls`, `NkPlanSurfaces`), vérifie les règles comme un banc
(`NkPlanCheckRooms`), dessine une feuille A3 par niveau, le plan de masse, les façades et les coupes
(`NkPlanSvgLevel`, `NkPlanHtmlDrawingSet`), et construit la maquette 3D exportée en OBJ et MTL (`NkPlanBuildModel`,
`NkPlanModelObj`). Module sans interface, sans bibliothèque standard ; un texte abîmé est refusé, jamais deviné.

**Unités.** Les longueurs sont des entiers en dix-millièmes de mètre (`NK_PLAN_UNITS_PER_METER`), les angles en
dix-millièmes de degré, les surfaces en quarts (`NK_PLAN_QUARTERS_PER_M2`). La maquette travaille en demi-unités.

**Fils.** Toutes les fonctions sont pures (elles ne lisent que leurs arguments) et peuvent tourner dans plusieurs fils
sur des documents distincts, à une réserve près : la mutation de banc (`NkPlanActiveMutation`, variable
`NK_PLAN_MUTATION`) est lue au premier appel ; le faire depuis un seul fil.

## Ce qu'il fournit (`src/NKPlan/`)

| En-tête | Contenu | Page longue |
|---|---|---|
| `NkPlanDocument.h` | Le document, son lecteur, son écrivain, les nombres, les règles écrites | `Docs/reference/fr/NKPlan/NkPlanDocument.md` |
| `NkPlanSurfaces.h` | Les murs déduits et les surfaces nettes | `Docs/reference/fr/NKPlan/NkPlanSurfaces.md` |
| `NkPlanRules.h` | Le contrôle « pieces » (recouvrements, trous, minimums) | `Docs/reference/fr/NKPlan/NkPlanRules.md` |
| `NkPlanShapes.h` | La géométrie des formes (salles rondes et polygonales, arcs, toits, escaliers) | `Docs/reference/fr/NKPlan/NkPlanShapes.md` |
| `NkPlanDrawing.h` | Les feuilles SVG des niveaux, le plan de masse, le dossier HTML | `Docs/reference/fr/NKPlan/NkPlanDrawing.md` |
| `NkPlanElevations.h` | Les façades et les coupes | `Docs/reference/fr/NKPlan/NkPlanElevations.md` |
| `NkPlanModel.h` | La maquette 3D, l'export OBJ et MTL, les vues | `Docs/reference/fr/NKPlan/NkPlanModel.md` |
| `NkPlanSheet.h` | En-tête INTERNE : la feuille A3 commune (repère, textes, cotes, cartouche) | `Docs/reference/fr/NKPlan/NkPlanSheet.md` |

## Dépendances

NKCore, NKPlatform, NKMemory, NKContainers, NKFileSystem (lecture et écriture des fichiers), NKThreading, NKLogger,
NKMath (sinus, cosinus, racine des formes). Voir `NKPlan.jenga`.

## Exemple

`Docs/exemples/Runtime/NKPlan/maison.cpp`, compilé, lié et exécuté ; sa sortie exacte est
`Docs/exemples/Runtime/NKPlan/maison.attendu`. Il lit deux pièces écrites en texte, puis :

```cpp fragment
NkPlanDocument doc;
NkPlanError error;
if (!NkPlanRead(text, sizeof(text) - 1u, doc, error)) {
    NkPrintln("refusé : {}", error.message.CStr());
    return 1;
}

const NkPlanLevel &groundFloor = doc.buildings[0].levels[0];
NkVector<nk_int64> quarters;
NkPlanSurfaces(doc, groundFloor, quarters);
NkPrintln("{} : {} m² nets", groundFloor.rooms[0].name.CStr(), NkPlanQuartersText(quarters[0]).CStr());
```

Sortie : `Chambre : 10.752000 m² nets` (une chambre de 4 x 3 m, moins ses murs : 3,84 x 2,80 m).

Construire et lancer l'exemple, depuis la racine du dépôt :

```bash
NK_DOC_EXEMPLES=1 jenga build --target NkDocEx_NKPlan_maison --config Debug
```

Le 25/12, l'exemple a été construit (0 avertissement) et exécuté depuis la racine : code 0, sortie identique à
`maison.attendu`. Son édition de liens demande NKMath, que NKPlan appelle : `Docs/exemples/NkDocExemples.jenga` le
donne (`_DEPS_EN_PLUS`) ; sans cette ligne, les références à `NkSin`, `NkCos`, `NkSqrt`, `NkAsin` restent indéfinies.

## Noms en anglais (24/12/2026)

Les noms du code sont passés en anglais par `Tools/EnglishNaming/nk_rename.py` avec la table
`Tools/EnglishNaming/tables/rename_NKPlan.tsv`, et les fichiers par `files_NKPlan.tsv` (`NkPlanDessin` ->
`NkPlanDrawing`, `Formes` -> `Shapes`, `Regles` -> `Rules`, `Maquette` -> `Model`, `Feuille` -> `Sheet`). Les mots du
format `.nkplan` (`piece`, `porte`, `regle`...) et les valeurs de `NK_PLAN_MUTATION` restent en français : ce sont
des données, pas des noms du code. Les objets compilés sont identiques avant et après, au nom près, et le banc rend la
même sortie.

Le 25/12, la refonte a été reportée sur le code venu de main après elle (la fenêtre NKPlan.exe) : les emprises au sol
sorties du plan de masse (`NkPlanFootprints`, `NkPlanBuildingFootprint`), le trou mesuré par bloc de pièces et sa
contre-épreuve (`NK_PlanMutation_Hole_Single_Box`, `NK_PLAN_MUTATION=trou_boite_unique`). Ces noms sont en fin de
`rename_NKPlan.tsv`, dont la portée des noms publics couvre aussi les en-têtes et les appelants : rejouée sur main,
la table met aussi à jour l'application `Applications/NKPlan`.

## Construction et tests

```bash
jenga build --target NKPlanBanc --config Debug
Build/Bin/Debug-Windows/NKPlan/NKPlanBanc.exe          # 75 contrôles, tous OK
bash Kernel/Runtime/NKPlan/banc/contre_epreuves.sh Debug   # chaque mutation doit rendre le banc rouge
```

Le 25/12 : 75 OK, 0 ROUGE (dont `regle_trou_par_bloc`) ; `contre_epreuves.sh` : les 57 mutations rouges, le banc
vert sans mutation.

Le banc se lance depuis la racine du dépôt.
