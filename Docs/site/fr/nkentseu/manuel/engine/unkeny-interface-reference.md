---
titre: Unkeny : l'interface du jeu en détail (référence)
resume: Référence de l'interface du jeu : les genres d'éléments, les ancres et la zone sûre des téléphones, les styles et les thèmes, les traductions, les réglages enregistrés, la disposition par orientation, le format .nkgui et des exemples de scripts.
ordre: 47
menu: Interface : référence
rubrique: demarrer
cles: unkeny interface ui hud menu pause bouton texte image case glissière slider barre de vie progression saisie liste défilement ancre ancrage responsive zone sûre safe area encoche portrait paysage focus manette clavier animation fondu écran umg canvas
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page de référence créée le 07/12/2026 : reprend sans rien perdre l'ancien texte complet de unkeny-interface (raccourci sur le modèle du guide d'essai). Source : archive unkeny_interface_fr_avant.md.
-->

# L'interface du jeu en détail

Cette page est la référence de l'interface de ton jeu : tout ce que la page courte « L'interface de ton jeu » ne détaille pas (genres d'éléments, ancres, zone sûre, styles, thèmes, traductions, réglages, exemples). Lis d'abord la page courte, puis reviens ici quand tu cherches un détail.

![Animation : le HUD (barre de vie, score) ancré aux coins de l'écran, puis le menu de pause qui passe par-dessus le jeu.](images/unkeny-interface-hud.svg)

## Un élément d'interface est une entité

Dans Unkeny, un élément d'interface (un texte, un bouton, une barre de vie) est une **entité** qui porte le
composant **Élément d'interface** (`NkUiElement`). Comme dans Unity : un objet, un rectangle, un genre. L'arbre de
ton interface est la hiérarchie de la scène : un bouton rangé sous un panneau est dedans.

La racine d'un écran (le menu principal, le HUD, la pause) porte en plus **Écran d'interface** (`NkUiEcran`). Un
élément qui suit un objet du monde (la barre de vie au-dessus d'un personnage) porte **Interface dans le monde**
(`NkUiMonde`).

Parce que ce sont des composants décrits, tu as gratuitement :

- la **sauvegarde** avec la scène et les prefabs ;
- la carte **Détails** de l'éditeur, champ par champ ;
- la lecture et l'écriture de chaque champ **depuis un script**, avec les mêmes noms dans les six façons.

## Les genres

Le champ `genre` dit ce que l'élément dessine et comment il répond :

| genre | ce que c'est | ses champs à lui |
|---|---|---|
| 0 panneau | un fond (ou rien) qui contient et range ses enfants | `fond`, `bordure`, `arrondi` |
| 1 texte | un texte | `texte`, `tailleTexte`, `alignTexte`, `couleur` |
| 2 image | une image du projet, teintée | `image`, `couleur` |
| 3 bouton | un bouton ; `clics` compte les clics | `texte`, `action`, `actionCible` |
| 4 case | une case à cocher ; `valeur` vaut 0 ou 1 | `valeur` |
| 5 glissière | une valeur entre deux bornes, par pas | `valeur`, `valeurMin`, `valeurMax`, `pas` |
| 6 barre | une barre de progression : la barre de vie ; `segments` (n morceaux) et `formeBarre` (ligne ou anneau, `barShape = ring` dans le `.nkgui`) en font une barre segmentée ou circulaire qui suit sa valeur (une barre segmentée s'allume par morceaux entiers, arrondis au plus proche) | `valeur`, `valeurMax`, `couleur`, `segments`, `formeBarre` |
| 7 saisie | un champ où l'on tape | `texte` |
| 8 liste | une liste qui défile (molette, doigt) | `defilement` |

## Placer : ancres, pivot, position, taille

Chaque élément a deux **ancres** (`ancreMin`, `ancreMax`, de 0 à 1 dans son parent), un **pivot**, une
**position** et une **taille**, en points de la résolution de référence. C'est le RectTransform de Unity et
l'ancrage d'UMG :

- ancres confondues : l'élément garde sa taille, collé à ce point (un coin, un bord, le centre) ;
- ancres écartées : il s'étire avec son parent, et `taille` est ce qu'on ajoute.

Un parent peut aussi **ranger** ses enfants (`disposition`) : en ligne, en colonne, en grille, ou les uns sur les
autres, avec un `ecart`, un `rembourrage`, des `poids` (la part de la place restante), le `retourLigne`, et des
tailles minimales et maximales.

## Une interface qui s'adapte à l'écran

L'écran (`NkUiEcran`) met tout à l'**échelle** de sa résolution de référence (`reference`, `adapter` : 0 suit la
largeur, 1 la hauteur), comme le CanvasScaler de Unity. Il range l'écran dans des **classes** : portrait ou
paysage, étroit ou large (sous ou au-dessus de `rupture` points). Alors :

- un élément se **masque** selon la classe (`masquerSi`) ;
- un parent se **réorganise** : `dispositionEtroite` remplace sa disposition sur un écran étroit. Les boutons de
  la pause de l'exemple sont en ligne sur un ordinateur et en colonne sur un téléphone en portrait.

## La zone sûre

Sur un téléphone, l'encoche, l'îlot, les coins arrondis et la barre de navigation mangent une partie de l'écran.
Un écran dont `zoneSure` est vrai pose sa racine **dans la zone sûre** : rien ne passe sous l'encoche, dans les
deux orientations.

- Dans le **jeu exporté**, la zone sûre vient de l'appareil réel (NKWindow).
- Dans l'**éditeur**, elle vient du simulateur d'appareils du mode mobile : choisis un téléphone et une
  orientation, le viseur montre l'interface comme ce téléphone la montrera.
- Dans la **page HUD**, les écrans Portrait et Paysage montrent l'appareil choisi dans le **panneau des appareils** :
  le bouton « Appareil : … » de la barre **Voir** l'ouvre par-dessus les écrans, comme le bouton « Appareil : » de
  l'éditeur de scène. À gauche, la liste des appareils qui tournent, par famille (téléphones, puis tablettes et
  pliable), chacun avec sa taille, sa densité et son système ; elle défile à la molette ou par sa barre. Un clic sur
  un appareil le donne aux deux écrans. À droite, les propriétés de l'appareil choisi : sa taille en points et en
  pixels, sa densité, ses deux orientations, sa zone sûre en portrait et en paysage, ce qui est donné au jeu, sa
  découpe, ses coins et d'où viennent ces chiffres. Un clic hors du panneau, ou Échap, le ferme. C'est **un seul
  appareil pour tout l'éditeur**, comme le Device Simulator de Unity : un appareil choisi dans la page HUD devient celui
  de l'éditeur de scène, et celui que tu choisis dans la scène, la page HUD le montre (si la scène est sur le Bureau,
  la page montre le téléphone à encoche). La zone sûre est
  dessinée dans chaque écran. Un
  élément qui sort de l'écran ou de la zone sûre s'annonce **en rouge** à droite du titre de l'écran, avec son nom
  (« 0 hors de l'écran, 1 hors de la zone sûre · hors de la zone sure : Score »).

## Plusieurs écrans

Un écran s'ouvre et se ferme par son champ `ouvert`. Les écrans se dessinent par `couche` croissante ; les plus
hauts répondent d'abord. Un écran **modal** bloque ceux de dessous. Un écran dont `pauseJeu` est vrai arrête le
jeu tant qu'il est ouvert. Un écran dont `fermerSurRetour` est vrai se ferme sur Échap, le retour d'Android ou le
bouton B de la manette (une pause) : le jeu ne quitte pas.

## Sans script : les actions d'un bouton

Un bouton peut ouvrir ou fermer un écran tout seul, comme le onClick de Unity rempli dans l'éditeur : son champ
`action` et le **nom** de l'écran visé dans `actionCible`.

| action | ce que fait le clic |
|---|---|
| 0 | rien (un script peut réagir) |
| 1 ouvrir | ouvre l'écran `actionCible` |
| 2 fermer | ferme l'écran `actionCible` (vide : l'écran du bouton) |
| 3 basculer | ouvre ou ferme l'écran `actionCible` |
| 4 remplacer | ferme l'écran du bouton, puis ouvre `actionCible` |

## Jouer : souris, doigt, clavier, manette

L'interface répond à la souris et au doigt (survol, clic : appuyer puis relâcher sur le même élément), à la
molette, aux flèches et à la croix de la manette (le focus passe à l'élément voisin dans la direction), à Entrée et
A (valider), à Échap et B (retour), au retour arrière et au texte tapé. Un script donne le focus en écrivant
`veutFocus` à vrai.

Une **liste** défile à la molette et **au doigt**, comme sur un téléphone. On la glisse : elle suit le doigt. Un
doigt qui bouge de moins de 8 points reste un clic sur le bouton touché ; au-delà, c'est un défilement, et le bouton
n'est pas cliqué. Lâchée en mouvement, la liste continue sur son élan puis ralentit et s'arrête d'elle-même. Tirée
au-delà du premier ou du dernier élément, elle déborde à moitié (un quart de sa hauteur au plus), puis revient au
bord quand on la lâche. Un script la place en écrivant `defilement` (en points ; il est borné à la fin), la lance en
écrivant `vitesseDefilement` (en points par seconde), et lit `defilementMax`, ce qui dépasse :

```lua
local liste = Unkeny.FindByName("Scores")
Unkeny.SetFieldFloat(liste, "NkUiElement", "defilement", 0)            -- revenir en haut
Unkeny.SetFieldFloat(liste, "NkUiElement", "vitesseDefilement", 900)   -- la lancer vers la fin
```

Les animations simples se lancent par le champ `anim` (1 apparition, 2 fondu entrant, 3 fondu sortant, 4 à 7
glissements) et durent `animDuree` secondes ; `animRelancer` à vrai la rejoue. Un fondu sortant fini ferme son
écran.

## Depuis un script

Tout se lit et s'écrit par les champs, dans les six façons, avec les mêmes noms. En Lua :

```lua
local Hud = Unkeny.Script("Hud")
function Hud:EveryFrame(dt)
  local vie = Unkeny.FindByName("Vie")
  Unkeny.SetFieldFloat(vie, "NkUiElement", "valeur", 35)          -- la barre de vie suit les points de vie
  Unkeny.SetFieldText(Unkeny.FindByName("Score"), "NkUiElement", "texte", "Score : 42")
  local n = Unkeny.GetFieldInt(Unkeny.FindByName("BoutonPause"), "NkUiElement", "clics")
  if n ~= nil and n >= 1 then
    Unkeny.SetFieldBool(Unkeny.FindByName("Pause"), "NkUiEcran", "ouvert", true)
    Unkeny.SetFieldBool(Unkeny.FindByName("Reprendre"), "NkUiElement", "veutFocus", true)
  end
end
```

En Blueprint, ce sont les nœuds **Get Component Field** et **Set Component Field** (Float, Integer, Boolean,
String) avec **Find Entity By Name** ; en C++, `GetFieldInt`, `SetFieldText`... de la classe `Unkeny::Script` ;
en Python, C# et AngelScript, les mêmes fonctions du module `Unkeny`.

**Les noms anglais.** Les fonctions des scripts sont en anglais ; les composants et leurs champs gardent, dans le
fichier de scène et le panneau Détails, leurs noms français. Un script peut écrire l'un ou l'autre : `"UiElement"`
vaut `"NkUiElement"`, `"UiScreen"` vaut `"NkUiEcran"`, `"text"` vaut `"texte"`, `"value"` vaut `"valeur"`,
`"clicks"` vaut `"clics"`, `"open"` vaut `"ouvert"`, `"wantsFocus"` vaut `"veutFocus"`, et ainsi de suite pour tous les
champs de l'interface (l'indice est gardé : `"points.position[2]"` vaut `"sommets.position[2]"`). Le même exemple, en
anglais, donne exactement le même jeu :

```lua
Unkeny.SetFieldFloat(vie, "UiElement", "value", 35)
local n = Unkeny.GetFieldInt(Unkeny.FindByName("BoutonPause"), "UiElement", "clicks")
Unkeny.SetFieldBool(Unkeny.FindByName("Pause"), "UiScreen", "open", true)
```

Un script peut aussi **réagir** : `WhenUiClicked(element)`, `WhenUiValueChanged(element, valeur)`,
`WhenUiHovered(element, entre)`, `WhenUiFocusChanged(element, gagne)`, `WhenUiTextSubmitted(element, texte)`. Un
événement va à l'élément, puis à chacun de ses ancêtres : un seul script posé sur l'écran (le HUD, la pause) reçoit
les clics de tous ses boutons. Le joueur exporté et le mode Jouer de l'éditeur les livrent après chaque image de
l'interface. Ils arrivent **aussi quand le jeu est en pause** (la touche P, ou un écran qui la demande) : le jeu ne
bouge plus, mais un bouton « Reprendre » scripté reçoit son clic, comme dans Unity ou Unreal.

```lua
local Pause = Unkeny.Script("Pause")             -- posé sur l'écran « Pause »
function Pause:WhenUiClicked(element)
  if Unkeny.NameIs(element, "Reprendre") then
    Unkeny.SetFieldBool(Unkeny.FindByName("Pause"), "NkUiEcran", "ouvert", false)
  end
end
```

Pour créer un élément en cours de jeu : `UiCreate(parent, genre, nom)` et `UiCreateScreen(nom)` (Blueprint :
**UI Create**, **UI Create Screen**).

## Styles et thèmes

Un **style** est une entité nommée qui porte le composant **Style d'interface** (`NkUiStyle`) : fond, fond survolé,
fond pressé, couleur, bordure, arrondi, taille du texte. Un élément le désigne par son champ `style` (par exemple
« Danger »). Ce que le style définit l'emporte sur l'élément ; ce qu'il laisse à 0 (ou un arrondi négatif) reste à
l'élément. Changer le style change tous les éléments qui le portent, en édition comme en jeu, et un script le peut :

```lua
Unkeny.SetFieldInt(Unkeny.FindByName("Danger"), "NkUiStyle", "fond", 817914111)        -- un vert, en RVBA
Unkeny.SetFieldText(Unkeny.FindByName("Quitter"), "NkUiElement", "style", "Danger")
```

Un **thème** (`NkUiTheme`) se pose sur la racine d'un écran : les couleurs de chaque genre (fond, panneau, bouton au
repos, bord, texte, accent) pour tout l'écran. Un menu clair et un HUD sombre peuvent vivre dans le même jeu. Sans
thème, l'écran garde les couleurs par défaut. Styles et thèmes se sauvent avec la scène et s'annulent (Ctrl+Z).

Les styles et les thèmes se pilotent de la même façon dans les six façons, avec les mêmes noms. Changer l'accent du
thème d'un écran :

```lua
Unkeny.SetFieldInt(Unkeny.FindByName("Menu"), "NkUiTheme", "accent", 16711935)          -- Lua
```

```python
Unkeny.SetFieldInt(Unkeny.FindByName("Menu"), "NkUiTheme", "accent", 16711935)          # Python
```

```csharp
Unkeny.SetFieldInt(Unkeny.FindByName("Menu"), "NkUiTheme", "accent", 16711935);         // C#
```

```cpp fragment
Unkeny::SetFieldInt(Unkeny::FindByName("Menu"), "NkUiTheme", "accent", 16711935);       // AngelScript
SetFieldInt(FindByName("Menu"), "NkUiTheme", "accent", 16711935);                       // C++ (Unkeny::Script)
```

En Blueprint : **Find Entity By Name** puis **Set Component Field (Integer)**, composant `NkUiTheme`, champ
`accent`. Une couleur s'écrit en RVBA dans un entier : 16711935 est 0x00FF00FF, un vert opaque.

### Images en 9 tranches et thèmes faits d'images

Une image (genre Image) peut s'étirer **sans déformer ses coins** : `tranche` est la part de l'image gardée entière à
chaque coin (de 0 à 0,5 ; 0,25 garde un quart de chaque côté), `tranchePts` la taille de ces coins à l'écran, en
points (16 si rien n'est donné). Seul le milieu s'étire ; un coin plus grand que l'élément est réduit à sa moitié.

Un **style** peut porter une image : `image` (au repos), `imageSurvol`, `imagePresse`, avec ses `tranche` et
`tranchePts`. Le fond d'un bouton, d'un panneau, d'une saisie, d'une barre ou d'une liste de ce style est alors
cette image, selon l'état, et non plus une couleur unie.

Un **paquet de thème** réunit les styles d'un même habillage sous un préfixe : « Bois.Bouton », « Bois.Panneau »,
« Pierre.Bouton »... Le champ `paquet` du thème de l'écran (`NkUiTheme`) dit lequel s'applique : un élément du style
« Bouton » prend « Bois.Bouton » si le paquet est « Bois », et « Bouton » tout court si le paquet n'en a pas. Changer
ce seul champ change tout l'écran d'un coup :

```lua
Unkeny.SetFieldText(Unkeny.FindByName("Menu"), "NkUiTheme", "paquet", "Pierre")
```

### Une police par élément, son contour et son ombre

Chaque élément qui porte un texte peut **nommer sa police** dans le champ `police` :

- un nom de police **embarquée** dans le moteur (« Inter », « Roboto », « DroidSans », « DroidSerif », « Karla »,
  « Cousine », « SourceCodePro », « DejaVuSansMono », « ProggyClean », « ProggyTiny ») : elle existe sur toutes les
  plateformes, téléphone compris, sans fichier à livrer ;
- sinon un fichier **.ttf** ou **.otf** du projet, relatif au dossier du jeu (« Polices/Titre.ttf »). Un nom qui
  contient « .. » ou qui commence par un chemin absolu est refusé : un script ne lit rien hors du projet.

Un nom vide, inconnu ou illisible ne casse rien : le texte prend la police par défaut. Un nom déjà essayé ne se relit
jamais, et huit polices nommées au plus sont gardées à la fois. La disposition **mesure** chaque texte avec sa propre
police : un texte ajusté à sa largeur prend la taille que SA police permet, pas celle d'une autre.

`contourTexte` et `ombreTexte` sont deux couleurs (0xRRGGBBAA ; 0 : aucun) : le contour entoure chaque lettre, l'ombre
se pose en bas à droite. Un **style** peut donner les trois (`police`, `contourTexte`, `ombreTexte`) : ce qu'il définit
l'emporte sur l'élément, et le paquet du thème s'applique aussi (« Bois.Titre » peut avoir sa propre police).

```lua
local titre = Unkeny.FindByName("Titre")
Unkeny.SetFieldText(titre, "NkUiElement", "police", "DroidSerif")
Unkeny.SetFieldInt(titre, "NkUiElement", "contourTexte", 255)       -- noir opaque
Unkeny.SetFieldText(Unkeny.FindByName("Gros"), "NkUiStyle", "police", "Karla")
```

Les mêmes appels existent en Blueprint, en C++, en Python, en C# et en AngelScript, avec les mêmes noms.

### Les traductions

Un texte se traduit par une **clé** : le champ `cle` d'un élément (« menu.jouer »). Les traductions vivent dans le
dossier du jeu, un fichier par langue, au format des langues de NKGui : `Langues/fr.lang`, `Langues/en.lang`...,
une paire `cle=texte` par ligne ; les lignes vides et celles qui commencent par « # » sont ignorées.

```
# Langues/en.lang
menu.jouer=Play
menu.quitter=Quit
```

La **langue de la scène** est le composant `NkUiLangue` (champ `langue` : « fr », « en »...), posé sur une entité,
souvent la racine du menu principal. Chaque trame, les éléments à clé prennent le texte de cette langue ; changer la
langue (ou recharger les fichiers) se voit à la trame suivante, sans redémarrer. Une clé absente s'affiche telle
quelle : on voit tout de suite ce qui manque. Cette langue est PROPRE AU JEU : celle de l'éditeur ne change pas.

```lua
Unkeny.SetFieldText(Unkeny.FindByName("Reglages"), "NkUiLangue", "langue", "en")
```

### Le jeu exporté emporte ses langues et ses polices

À l'export (Construire, pour Windows comme pour Android), la cuisson recopie dans le jeu ce que son interface lit
pendant la partie : chaque `Langues/<code>.lang` du projet, et chaque police **fichier** que nomme un élément ou un
style de n'importe quelle scène du projet (« Polices/Titre.ttf » arrive en `Polices/Titre.ttf` dans le jeu). Les
polices embarquées n'ont rien à recopier. Une police nommée mais absente du projet est écrite au Journal de la
construction : le jeu dessinerait ce texte avec la police par défaut, et tu le sais avant de livrer.

### Les réglages enregistrés

Un **réglage** (le volume, la qualité, le pseudo...) est une entité nommée qui porte le composant `NkUiReglage` :
son `genre` (0 réel, 1 entier, 2 booléen, 3 texte) et sa valeur (`reel`, `entier` ou `texte`). Une glissière, une
barre, une case ou un champ de saisie s'y **lie** par son champ `reglage` (le nom du réglage). La liaison va dans les
deux sens : le joueur qui déplace la glissière change le réglage ; un script qui change le réglage fait bouger la
glissière. Un entier est arrondi, et la glissière se pose sur la valeur gardée.

Le jeu exporté relit ses réglages au démarrage et les réécrit quand l'un d'eux change (une fois, jamais à chaque
image) : un fichier `<nom du jeu>.reglages` dans le dossier des données de l'utilisateur, une ligne `nom=valeur` par
réglage. Un fichier abîmé ne casse rien : les lignes illisibles et les noms inconnus sont ignorés.

```lua
Unkeny.SetFieldText(Unkeny.FindByName("Glissiere"), "NkUiElement", "reglage", "Volume")
Unkeny.SetFieldFloat(Unkeny.FindByName("Volume"), "NkUiReglage", "reel", 0.8)
```

## Portrait et paysage : une disposition par orientation

Un jeu peut imposer le paysage ou le portrait (le réglage Orientation du projet), ou laisser l'appareil tourner. Pour
que l'interface reste belle dans les deux sens, un élément peut porter le composant **Disposition par orientation**
(`NkUiOrientation`) : une disposition en **portrait** et une autre en **paysage** (ancres, pivot, position, taille,
visibilité, ordre). Quand l'écran tourne, l'élément passe de l'une à l'autre :

- en `duree` secondes (0 : d'un coup ; 10 au plus), selon `courbe` : 0 linéaire, 1 douce (par défaut), 2 sortie
  (part vite, arrive doucement), 3 entrée ;
- la position, la taille, les ancres et le pivot glissent ; l'ordre change au départ ; un élément qui doit apparaître
  apparaît au départ, un élément qui doit disparaître disparaît à l'arrivée ;
- si l'écran retourne en pleine transition, l'élément repart d'où il est.

Les champs de l'élément sont toujours la disposition de l'orientation **montrée** : le déplacer (à la souris dans le
viseur, ou par un script) écrit dans celle-là. Écrire l'autre variante ne bouge rien avant la rotation. Ainsi tu
poses ton menu en portrait, tu échanges, tu le poses en paysage.

```lua
local carte = Unkeny.FindByName("Carte")
-- en paysage : ancrée en haut à droite, plus large
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysageAncreMin", 1, 0)
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysageAncreMax", 1, 0)
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysagePivot", 1, 0)
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysagePosition", -30, 40)
Unkeny.SetFieldVec2(carte, "NkUiOrientation", "paysageTaille", 400, 60)
Unkeny.SetFieldFloat(carte, "NkUiOrientation", "duree", 0.25)
Unkeny.SetFieldInt(carte, "NkUiOrientation", "courbe", 2)
```

Les mêmes appels existent en Blueprint, en C++, en Python, en C# et en AngelScript. Une valeur non finie écrite par
un script est remplacée par la valeur montrée ; une durée négative ou non finie vaut 0.

## Une interface en .nkgui, actif du projet

Une interface s'écrit aussi dans un fichier `.nkgui`, le format de NKGui et de l'éditeur de maquettes NKUIDesign :
un rôle par bloc (`Button "jouer" { ... }`), ses propriétés dedans. Unkeny le lit avec le même lecteur
(`NkGuiArchive`) et en fait des éléments :

- **Les rôles** : `Panel` (libre), `VBox`, `HBox`, `Grid`, `Overlay`, `Text`, `Image`, `Button`, `Checkbox`,
  `Slider`, `Progress`, `TextField`, `ListBox` (et des synonymes de NKGui : `Column`, `Row`, `Label`, `Switch`...).
  Un rôle inconnu devient un panneau qui garde ses enfants ; les sections qui ne sont pas des éléments (`theme`,
  `behavior`, `appearance`...) sont comptées et laissées de côté.
- **Les propriétés** : `text` (ou `label` ; `"@t:menu.jouer"` désigne une clé de traduction), `size`, `pos`,
  `anchors = (x0, y0, x1, y1)`, `pivot`, `padding`, `gap`, `align = Center`, `color = #F5B83D`, `background`,
  `value`, `min`, `max`, `step`, `checked`, `bind = "Volume"` (un réglage enregistré), `enabled`, `visible`,
  `action` et `target` (ce que fait le bouton seul). Une valeur illisible ou non finie est refusée : l'élément garde
  sa valeur de départ.
- **Recharger** le même fichier met à jour les éléments du même nom, sur place : rien ne se double, et l'état du jeu
  (les clics, le focus) reste. Un fichier que le lecteur refuse ne crée rien.
- **L'actif du projet** : `NkUiEnregistrerInterface(scene, ecran, "Interfaces/Menu.nkgui")` écrit les éléments d'un
  écran (seules les valeurs qui diffèrent de celles de leur rôle), `NkUiChargerInterface(scene, ecran, chemin)` les
  relit. Le fichier se lit et se corrige à la main, et se compare ligne à ligne.

L'exemple compilé, vérifié par son banc, est `Engine/Unkeny/exemples/interface_nkgui.cpp` (dans le dépôt d'Unkeny) :

```cpp fragment
const char *doc = "nkgui 0.4\n"
                  "widgets {\n"
                  "  VBox \"colonne\" {\n"
                  "    gap = 12\n"
                  "    align = Center\n"
                  "    Text \"titre\" { text = \"Pause\"  fontSize = 40 }\n"
                  "    Button \"reprendre\" { text = \"@t:pause.reprendre\" }\n"
                  "    Slider \"volume\" { max = 1  step = 0.1  value = 0.8  bind = \"Volume\" }\n"
                  "  }\n"
                  "}\n";
const ecs::NkEntityId ecran = NkUiCreerEcran(*scene, "Pause");
const NkUiStatsNkgui st = NkUiImporterNkgui(*scene, ecran, doc, longueur); // 4 éléments créés
NkString texte;
NkUiExporterNkgui(*scene, ecran, texte); // le même menu, en .nkgui
```

## Dans l'éditeur

- Le **viseur** montre l'interface comme le jeu **quand tu lances ou que tu simules** (Jouer, Simuler) : sur le
  bureau, ou dans l'écran de l'appareil choisi (téléphone, tablette, navigateur...), avec sa zone sûre. Elle ne
  déborde jamais de cet écran, et en Jouer le jeu non plus : l'appareil reste entier dans la vue.
- En **édition**, l'interface n'est **pas** dessinée dans la vue de scène : elle a son propre éditeur, la page HUD
  (et son bouton **Comme en jeu**). Son entité reste dans l'Outliner et dans les Détails. La bascule **Afficher
  l'interface**, dans la barre de la vue (et au menu Réglages), la montre quand même ; elle est éteinte par défaut
  et retenue pour chaque projet (`vue.interface=1` dans le `.nkprojet`).
- **Ajouter > Interface de jeu** pose un écran, ou un élément (panneau, texte, image, bouton, case, glissière,
  barre de progression, champ de saisie, liste) : dans l'élément choisi s'il en contient d'autres (un écran, un
  panneau, une liste), à côté de lui sinon, et dans un écran neuf s'il n'y en a aucun. Il reçoit un nom libre
  (« Bouton », « Bouton 2 »...) et devient le choix. Ctrl+Z le retire.
- En **édition**, avec **Afficher l'interface**, un clic sur un élément d'interface le **choisit** (ses Détails s'ouvrent) ; le tirer le
  **déplace**, et Ctrl+Z le remet à sa place (un geste, une annulation). L'élément choisi a son contour et ses deux
  ancres. Le reste se règle dans les Détails.
- En **jeu** (Jouer), l'interface répond à la souris du viseur ; les actions des boutons se font.
- **Ajouter > Interface de jeu > Disposition par orientation** pose ce composant sur l'élément choisi (ses deux
  dispositions valent la sienne ; Ctrl+Z le retire). Le bouton **Portrait / Paysage** en haut à droite du viseur (ou
  **Échanger portrait et paysage** dans le même menu) fait tourner le téléphone simulé ; sur le bureau, il prend le
  premier téléphone du catalogue. En édition, la disposition change d'un coup ; en jeu, la transition s'anime.

## Le HUD animé : la page HUD

Un **actif HUD** est un `.nkgui` du Contenu (par exemple `Contenu/Interfaces/Partie.nkgui`) : ses éléments (la
section `widgets`) et ses animations (la section `animations`, qu'un lecteur plus ancien laisse de côté).

- **La créer** : dans le Contenu, clic droit > **Interface (HUD)…** (ou **+ Ajouter** > **Interface (HUD)…**). Donne-lui
  un nom (« Partie » est proposé) : c'est un fichier, `Contenu/Interfaces/<Nom>.nkgui` (le dossier est créé s'il manque),
  qui porte un écran vide, et il s'ouvre aussitôt dans la page HUD. Un nom déjà pris est refusé, et la boîte le dit.
  Dans les Détails d'une entité qui porte le composant **Interface (HUD)**, **Créer…** à côté de son actif fait de même
  et branche l'interface créée sur l'entité (Ctrl+Z la débranche).
- **L'ouvrir** : double-clic dans le Contenu. Il s'ouvre dans un onglet « HUD : Partie.nkgui » : la hiérarchie à
  gauche, les propriétés à droite, et au milieu **trois écrans liés** à la taille des appareils (le Bureau
  1280 x 720, et l'appareil choisi dans le panneau « Appareil : … » de **Voir**, en paysage et en portrait, avec sa
  zone sûre ;
  au départ, le téléphone à encoche, 844 x 390 et 390 x 844). Choisis un élément
  dans la hiérarchie ou dans un écran : il est entouré dans les trois. **Comme en jeu** le montre aussi par-dessus la
  vue de la scène, sans qu'on puisse l'y prendre.
- **Les deux frises**, sous les écrans. À gauche, la liste des séquences et des animations, et **+ Nouvelle
  animation** : une animation à clés, une séquence, ou d'après un modèle (Pulsation : l'élément choisi grandit puis
  revient, en boucle ; Apparition : il apparaît en fondu).
  - La **frise de séquence** enchaîne des animations : chaque segment est une animation posée sur une rangée.
    **+ À la séquence** ajoute l'animation choisie à la fin ; le **+** d'une rangée la pose au curseur ; glisse un
    segment pour le déplacer, tire son bord pour le répéter.
  - La **frise des clés** montre les pistes de l'animation choisie. **+ Piste** propose, pour l'élément choisi :
    Transformation (position, rotation, échelle, pivot), Apparence (couleur, opacité, fond, contour, ombre), Contenu
    (texte, image, valeur, taille de police), Disposition (taille, marges, écart, visible), et **Toute propriété…**
    (chaque champ décrit de l'élément). **◆** pose une clé au curseur avec la valeur de l'élément : change-la dans
    les propriétés, puis ◆. Un double-clic dans la frise pose une clé ; glisse les losanges ; l'interpolation se
    choisit dans la barre. Lecture, boucle et **Arrêter**.
  - L'**aperçu** suit le curseur dans les trois écrans ; il n'écrit rien dans l'actif.
- **Enregistrer** (ou Ctrl+S) écrit le `.nkgui`. Les entités de la scène qui montrent cet actif le rechargent.
- **Dans la scène** : ajoute à une entité le composant **Interface (HUD)** et donne-lui son actif
  (`Contenu/Interfaces/Partie.nkgui`). Ses éléments apparaissent sous elle, dans le viseur, en Jouer et en Simuler (en édition, avec **Afficher
  l'interface**) ; ils ne sont ni dans
  l'Outliner ni écrits dans la scène, car ils vivent dans l'actif (un clic dessus choisit l'entité). **Joue : à
  l'ouverture** (`aOuverture`) lance au chargement `joue`, sinon la première séquence, sinon la première animation.
  Le joueur fait de même au chargement de la scène.
- **Depuis un script**, dans les six façons, par les mêmes fonctions que le reste de l'interface. En Lua :

```lua
local score = Unkeny.FindByName("Score")                          -- trouver un élément par son nom
Unkeny.SetFieldText(score, "NkUiElement", "texte", "Score : 7")   -- changer son texte
local t = Unkeny.GetFieldText(score, "NkUiElement", "texte")      -- le lire
Unkeny.SetFieldFloat(Unkeny.FindByName("Vie"), "NkUiElement", "valeur", 25)
Unkeny.SetFieldBool(score, "NkUiElement", "visible", false)       -- le cacher
local hud = Unkeny.FindByName("HUD")                              -- l'entité qui porte « Interface (HUD) »
Unkeny.SetFieldText(hud, "NkUiInterfaceHud", "joue", "Pulse")     -- l'animation (une séquence : sequence = true)
Unkeny.SetFieldBool(hud, "NkUiInterfaceHud", "relancer", true)    -- la lancer depuis le début
```

  Pour l'arrêter : `SetFieldBool(hud, "NkUiInterfaceHud", "enLecture", false)`. Tu peux poser **plusieurs scripts**
  sur le même HUD : un clic (`WhenUiClicked`) arrive à chacun d'eux. Le banc `UnkenyEditor --banc-interface`
  (« Scripts du HUD ») joue ce scénario en Blueprint, C++, Lua, Python, C# et AngelScript, et compare les six ;
  `UnkenyEditor --banc-page-hud` éprouve la page, ses frises et l'actif dans la scène ;
  `UnkenyEditor --banc-hud-appareils` passe un HUD sur chaque appareil qui tourne (Android d'abord), en portrait et
  en paysage, selon la résolution et en taille physique, et vérifie que chaque coin reste à sa marge de la zone sûre ;
  il éprouve aussi le panneau des appareils (il défile, un clic change l'écran, les propriétés sont les bonnes).

## Le C++ du moteur

Pour construire une interface en C++ : `NkUiCreerEcran(scene, "HUD")`, `NkUiCreer(scene, parent, genre, nom)`,
`NkUiAncrer(...)`, `NkUiPoserTexte(...)`, `NkUiOuvrirEcran(scene, id, vrai)`, `NkUiTrouverEcran(scene, nom)`.
L'ordre d'une image : `NkUiAvancer` (les animations), `NkDisposerInterface` (la place de chacun),
`NkUiInteragir` (les entrées), `NkDessinerInterface` (le dessin, par NKGui). L'exemple complet (menu principal,
HUD avec barre de vie et score, pause) est `NkUiConstruireExemple`, ses actions `NkUiExempleActions`.

## Essayer

Depuis le dossier `Nkentseu\` :

- `UnkenyPlayer --cuire-exemple-interface=DOSSIER` cuit un petit jeu avec l'exemple ;
- `UnkenyPlayer --cuire-exemple-interface-langues=DOSSIER` écrit un vrai projet (`DOSSIER/projet/` : ses langues et
  sa police) et le cuit comme l'export dans `DOSSIER/jeu/` : l'exemple en anglais, son titre dans la police du
  projet, ses boutons en DroidSerif ; `--jeu=DOSSIER/jeu/` le joue ;
- `UnkenyPlayer --jeu=DOSSIER --taille=540x1170 --marges=64,34,0,0 --zone-sure` le joue comme un téléphone en
  portrait à encoche ; `--ui-pilote=Jouer@10,BoutonPause@30` clique pour toi ;
- `UnkenyEditor --banc-interface`, `--banc-interface-appareils`, `--banc-interface-viseur` : les bancs ;
- `UnkenyPlayer --banc-interface-livraison` : un clic du joueur arrive au script, dans les six façons, jeu en
  pause compris.
