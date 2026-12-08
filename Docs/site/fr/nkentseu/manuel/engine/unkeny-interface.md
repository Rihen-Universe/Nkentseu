---
titre: Unkeny : l'interface du jeu (menus, HUD, pause)
resume: Les menus, le HUD et la pause de ton jeu, faits d'entités. Textes, images, boutons, cases, glissières, barres de vie, champs de saisie, listes ; ancres, lignes, colonnes, grilles ; une interface qui s'adapte à l'écran et respecte la zone sûre des téléphones. Pilotée sans script, ou en Blueprint, C++, Lua, Python, C# et AngelScript.
ordre: 46
menu: Interface du jeu
rubrique: demarrer
cles: unkeny interface ui hud menu pause bouton texte image case glissière slider barre de vie progression saisie liste défilement ancre ancrage responsive zone sûre safe area encoche portrait paysage focus manette clavier animation fondu écran umg canvas
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle de unkeny-guide-essai (07/12/2026) et raccourcie (492 lignes avant). L'ancien texte complet (genres, ancres, zone sûre, styles, thèmes, traductions, réglages enregistrés, disposition portrait et paysage, exemples de scripts dans les six langages, C++ du moteur) est gardé tel quel dans E:\Rihen_Rendus\unkeny_docs_pages_a\unkeny-interface_fr_avant.md (et _en_avant.md). L'ancienne animation est retirée de l'affichage ; son fichier reste dans images/ :
- ![Animation : le HUD (barre de vie, score) ancré aux coins de l'écran, puis le menu de pause qui passe par-dessus le jeu.](images/unkeny-interface-hud.svg)
  Raison : un schéma animé, pas l'éditeur ; les vraies captures montrent le menu Ajouter et le réglage de l'interface.
-->

# L'interface de ton jeu

Cette page t'apprend à poser le HUD (les chiffres et les barres par-dessus le jeu) et les menus.

Dans Unkeny, un élément d'interface est une **entité**, c'est-à-dire un objet de la scène. Un texte, un bouton ou une barre de vie sont des éléments d'interface. Chacun porte le composant « Élément d'interface ».

## Poser un élément

Clique sur **Ajouter**, dans la barre du haut, puis choisis « Interface de jeu ». Tu y trouves un écran et les éléments : panneau, texte, image, bouton, case, glissière, barre de progression, champ de saisie, liste.

![Le menu Ajouter : la ligne « Interface de jeu » est encadrée, avec ses 12 choix.](images/unkeny-interface-menu.webp)

L'élément se pose dans l'élément choisi s'il peut en contenir d'autres, à côté de lui sinon. Il reçoit un nom libre, comme « Bouton 2 ». Ctrl+Z le retire.

## Le voir dans la vue

Par défaut, l'interface n'est pas dessinée en édition. Allume **Afficher l'interface**, dans la barre de la vue : tu la vois, tu peux la choisir d'un clic et la tirer.

![La barre de la vue : le bouton « Afficher l'interface » est encadré.](images/unkeny-interface-afficher.webp)

Ses valeurs se règlent dans les **Détails** (le panneau de droite, qui montre l'objet choisi). Quand tu lances avec Jouer ou Simuler, l'interface apparaît comme dans le jeu. Les boutons répondent à la souris.

## Une interface qui s'anime : la page HUD

Un HUD animé est un fichier `.nkgui` du **Contenu** (le panneau des fichiers du projet). Pour le créer, fais un clic droit dans le Contenu, puis « Interface (HUD)… ». Donne-lui un nom : il s'ouvre dans la page HUD.

Au milieu, trois écrans montrent ton HUD sur le bureau et sur un téléphone, en paysage et en portrait. Dessous, des frises te laissent poser des animations, comme une pulsation ou une apparition en fondu. Ctrl+S enregistre.

Pour l'afficher dans la scène, ajoute à une entité le composant « Interface (HUD) » et donne-lui ce fichier.

## Pour aller plus loin

### Piloter l'interface depuis un script

Les six façons d'écrire un script lisent et changent les mêmes champs. En Lua :

```lua
local score = Unkeny.FindByName("Score")
Unkeny.SetFieldText(score, "NkUiElement", "texte", "Score : 7")
Unkeny.SetFieldBool(score, "NkUiElement", "visible", false)
local hud = Unkeny.FindByName("HUD")
Unkeny.SetFieldText(hud, "NkUiInterfaceHud", "joue", "Pulse")
```

### Le format .nkgui

C'est le format de NKGui et de NKUIDesign : un rôle par bloc (`Button "jouer" { ... }`) et ses propriétés dedans (`text`, `size`, `anchors`, `pivot`, `padding`, `gap`, `bind`, `action`...). Unkeny le lit avec `NkGuiArchive`. Recharger le même fichier met à jour les éléments du même nom sur place. `NkUiEnregistrerInterface` et `NkUiChargerInterface` écrivent et relisent un écran. L'exemple compilé est `Engine/Unkeny/exemples/interface_nkgui.cpp`.

### Le reste, dans la page de référence

Les genres d'éléments, les ancres et la zone sûre des téléphones, les styles et les thèmes, les traductions, les réglages enregistrés et la disposition par orientation sont dans [l'interface du jeu en détail](@/manuel/engine/unkeny-interface-reference).

### Les bancs

`UnkenyEditor --banc-interface` joue le scénario « Scripts du HUD » dans les six langages et compare les six. `--banc-page-hud` éprouve la page, ses frises et l'actif dans la scène. `--banc-hud-appareils` passe un HUD sur chaque appareil, en portrait et en paysage, et vérifie que chaque coin reste à sa marge de la zone sûre.
