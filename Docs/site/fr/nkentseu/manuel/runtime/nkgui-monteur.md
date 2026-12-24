---
titre: NKGui : le monteur, d'un document .nkgui à des widgets
resume: Le monteur lit une archive .nkgui et appelle les widgets immédiats que NKGui a déjà, image après image. Il monte l'état au repos, les conteneurs, les rôles qui dessinent et les zones de l'hôte ; ce qu'il ne sait pas honorer, il le compte et le nomme. C'est un en-tête seul : NKGui ne gagne aucune dépendance.
ordre: 73
versions: dev
cles: nkgui monteur montage document archive nkgui role conteneur host zone hote rapport compteurs en-tete seul nkserialization panel
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## La porte qui manquait

Au 14/09/2026, le format `.nkgui` était spécifié, illustré par une vingtaine de fichiers écrits à la main, lu
(`NkGuiArchive`), réécrit à l'octet et validé par rôle, mais **jamais monté**. Les seuls lecteurs de l'archive
mesuraient l'aller-retour ou posaient des diagnostics ; aucun fichier n'incluait à la fois l'archive et les widgets. Un
format que rien n'instancie décrit des interfaces que personne ne voit.

`NkGuiMonteur.h` est cette porte, et rien d'autre : il lit une `NkArchive` produite par `NkGuiArchive::Read` et appelle
les widgets que NKGui a **déjà**. Il n'écrit pas un widget de plus : chaque rôle du format avait sa fonction dans
`NkGuiWidgets.h` avant la première ligne du monteur.

## Un en-tête seul

NKGui ne dépend pas de NKSerialization. Lui ajouter cette dépendance tirerait NKReflection et NKFileSystem chez tous ses
utilisateurs, la faute que NKEditorKit a corrigée le 01/09 en retirant NKCanvas de son jenga. Le monteur est donc un
**en-tête seul**, non compilé (`NKGui.jenga` compile `src/**.cpp`), et c'est l'application qui l'inclut qui déclare
NKSerialization. Aucune dépendance ajoutée à NKGui, et aucun cycle.

## Ce qu'il monte

- l'**état au repos** du document : les conteneurs (`Window`, `Panel`, `VBox`, `HBox`, `Group`), leur `gap`, leur
  `align` et `justify`, les `Spacer`, et les rôles qui dessinent ;
- la **zone hôte** (`Host`, depuis le 17/09) : un rectangle que l'application remplit par le crochet `RemplirHote`.
  C'est la frontière du format : le document dit **où** et **quoi**, l'hôte garde **quand** et **comment**. Une zone que
  personne ne remplit se **signale** (hachures et nom) au lieu de disparaître ;
- les [dispositions](@/manuel/runtime/nkgui-coquille) d'un `DockSpace` du document, la
  [cible](@/manuel/runtime/nkgui-cibles) de chaque widget, les [images](@/manuel/runtime/nkgui-graphe-images), les
  [jetons et les langues](@/manuel/runtime/nkgui-jetons-langues).

Les états d'apparence hors repos (`Hover`, `Pressed`, `Focus`, `Disabled`), les comportements, les `Callback` et `bind`
relèvent de la [couche d'interaction](@/manuel/runtime/nkgui-interaction). Ce que le monteur ne sait pas honorer, il le
compte dans son rapport (`rolesInconnus`, `etatsNonAppliques`, `attributsNonHonores`, `invisibles`,
`ecartesParPlateforme`…) : un document qui se monte mal le dit au lieu de se taire.

## Deux choix à connaître

- **Le `Panel` n'ouvre pas `BeginPanel`.** `BeginPanel` pose une découpe ; un document imbrique des panneaux, et une
  découpe couperait la mesure au lieu de la rendre. Le monteur peint donc le fond (`PanelBackground`, la même
  primitive) et laisse le contenu dans le flux.
- **`items = [a, b]` et `values = [1, 2, 3]` sont des jetons nus.** Le lecteur d'archive le dit lui-même : un outil qui
  veut itérer dessus doit les analyser. Le monteur le fait donc, côté consommateur ; le format n'est pas touché.
