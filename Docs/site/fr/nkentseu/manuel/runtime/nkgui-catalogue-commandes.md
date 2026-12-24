---
titre: NKGui : le catalogue des composants et les commandes du document
resume: Le catalogue range les composants .nkgui par famille et catégorie, s'étend par greffon et se vérifie dans les deux sens contre les rôles du monteur. Les commandes prennent leur libellé et leur raccourci dans le document ; le C++ ne garde que la fonction.
ordre: 65
versions: dev
cles: nkgui catalogue composants famille categorie greffon registre heritage commandes raccourci libelle maj shift lierraccourci
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Le catalogue des composants

Rodolf, le 28/09/2026 : « ce que tu fais avec les icônes doit être fait avec les composants, et classé par
catégorie (widget, conteneur, fenêtre) et sous-catégorie : bouton, vbox, hbox, onglet, etc. » Puis : « les
utilisateurs pourraient grâce aux greffons ajouter leurs propres catégories et sous-catégories, et ajouter leurs
propres composants qui héritent ou non de composants existants. »

Cette seconde phrase change la nature de l'objet. Une table figée aurait répondu à la première et fermé la porte à la
seconde : un greffon ne s'ajoute pas à un tableau `static const`. `NkGuiCatalogue.h` est donc un **registre** ; les
rôles du format en sont le contenu de départ, pas la totalité. Chaque entrée porte sa famille, sa catégorie, son
héritage et l'extrait à coller.

### Une seconde liste, donc un danger nommé

La vérité des rôles est `NkGuiRoleDepuisNom` : c'est elle que le monteur consulte. Les entrées intégrées du catalogue
en sont une seconde liste, et deux listes qui peuvent se contredire finissent par le faire. `NkGuiCatalogueVerifier`
contrôle donc **dans les deux sens** :

- tout nom intégré doit se résoudre (sinon il annonce un rôle mort) ;
- tout rôle du format doit être au catalogue (sinon il est invisible).

Un seul sens ne suffirait pas : le premier laisserait un rôle neuf hors du catalogue pour toujours. Les entrées de
greffon échappent au premier sens : un composant apporté est un `component` du document, pas un rôle du monteur.

### Le registre copie les chaînes

Un greffon se décharge. S'il enregistrait des `const char*` de son propre module, le catalogue pointerait dans de la
mémoire libérée au premier déchargement, un défaut qui plante ailleurs et après coup. Les entrées sont donc copiées
dans des `NkString`.

## Les commandes : le document est la source

Le 28/09, devant `RegisterCommand("Vue: Hiérarchie", &CmdVueHierarchie, nullptr, "Ctrl+J")`, Rodolf a demandé :
« je croyais qu'on passait par des fichiers .nkgui ? » Cette ligne colle trois choses de nature différente :

| Morceau | Nature | Où il vit |
| --- | --- | --- |
| `&CmdVueHierarchie` | la fonction | le C++ |
| `"Vue: Hiérarchie"` | le libellé affiché | le document |
| `"Ctrl+J"` | le raccourci | le document |

Les deux dernières étaient déjà écrites dans le `.nkgui`, donc en double, et elles avaient déjà divergé : dans
NKUIDesign, `Ctrl+L` affichait « Verrouiller » et ouvrait l'inspecteur ; `Ctrl+R` et `Ctrl+Maj+Z` n'affichaient rien
et agissaient. Un raccourci écrit à deux endroits, c'est une promesse faite d'un côté et un câblage de l'autre, sans
personne pour les tenir d'accord. Avec `NkGuiCommandes.h`, le document donne le libellé et le raccourci ; le C++ ne
garde que la fonction.

### `Maj+` devient `Shift+`

Le comparateur de raccourcis de la coquille construit « Ctrl+ » (plus « Shift+ ») et **un** caractère tiré du nom de
la touche. Un `Ctrl+Maj+G` écrit en français ne pourrait donc jamais correspondre : il s'afficherait et ne partirait
pas. L'interface porte « Maj », le comparateur épelle « Shift » : la traduction se fait ici, en un seul endroit.

### Ce qui est refusé, et pourquoi c'est le cœur

`NkGuiRaccourciPeutPartir` rejette ce que le comparateur ne pourra pas reconnaître (`F1`, `Maj+1`, `Ctrl+,`, `Échap`,
`Suppr`, `Ctrl+Tab`…). La commande est alors enregistrée **sans** raccourci plutôt qu'avec un raccourci décoratif : un
raccourci affiché qui ne part pas est une promesse non tenue (un `Ctrl+1` s'est déjà affiché sans jamais se
déclencher). Le compteur `raccourcisRejetes` les nomme au lieu de les taire.

### `lierRaccourci = false` : le document affiche, quelqu'un d'autre lie

Certains gestes ont une seule porte, et ce n'est pas la table de commandes : `Ctrl+D`, `Ctrl+G`, `Ctrl+Maj+G`
appartiennent à la toile, qui seule connaît le mode d'édition, le popup ouvert et le renommage en cours. Les déclarer
deux fois a déjà coûté un défaut réel (NKUIDesign, 05/09) : une pression donnait deux copies de l'objet. Avec
`lierRaccourci = false`, l'entrée garde son raccourci à l'œil, la toile garde sa porte unique, et le compteur
`raccourcisNonLies` les compte.
