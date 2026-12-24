---
titre: NKGui : un design par plateforme dans le même document
resume: L'attribut platform choisit, à l'exécution, les widgets et les dispositions d'un document .nkgui pour le bureau, le mobile, le web, la console ou l'embarqué. Le choix se fait à la lecture et non à la compilation, ce qui rend l'aperçu mobile possible depuis un PC.
ordre: 66
versions: dev
cles: nkgui cible plateforme platform bureau mobile web console embarque responsive apercu nkuidesign document
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## La demande

Rodolf, le 27/09/2026 : « le système normalement doit pouvoir avoir des designs spécifiques par plateforme, par exemple
on peut conditionnellement intégrer des designs pour web, mobile et PC, vu que Nkentseu est multiplateforme […] et comme
en plus le responsive est défini, ça pourrait encore apporter plus au système. »

## Choisi à l'exécution, pas à la compilation

Un `.nkgui` se lit à l'exécution : il n'y a rien à compiler. C'est une chance. Une sélection à la compilation aurait
rendu l'aperçu impossible : NkUIDesign doit pouvoir **montrer** le design mobile depuis un PC, et un éditeur
d'interface qui ne montre pas l'interface n'en est pas un. En choisissant à l'exécution, tu obtiens tout ce que la
demande voulait, plus l'aperçu, pour un coût nul : la branche qui ne correspond pas n'est simplement pas montée.

La cible courante a deux sources, dans cet ordre : la plateforme compilée (le défaut, sans que personne n'ait rien à
dire) et l'hôte, qui peut la remplacer pour l'aperçu. Le défaut vient de `NkPlatform.h`.

## Une taxonomie qui n'est pas inventée ici

`NkPlatform.h` nomme déjà les familles : `NkIsDesktop`, `NkIsMobile`, `NkIsConsole`, `NkIsEmbedded`, `NkIsWeb`. En
écrire une autre liste aurait fait deux vérités sur « qu'est-ce qu'une plateforme ». Le fichier n'ajoute que les mots
du format, parce qu'un document s'écrit en mots : `Bureau` (ou `Desktop`), `Mobile`, `Web`, `Console`, `Embarque`.

## Une seule porte : l'attribut `platform`

Le format apprend **un attribut transverse**, admis partout où un attribut est déjà lu :

```text
Panel "tiroir"  { platform = Mobile        ... }   // mobile seulement
HBox  "barre"   { platform = [Bureau, Web] ... }   // deux cibles
Panel "detail"  { ... }                            // partout (le défaut)
layout "defaut" { platform = Mobile
  dock "outils" bottom 0.3
}
```

Pourquoi pas un qualificateur `Panel(Mobile) "tiroir"`, comme `appearance(Hover)` ? Parce qu'un état d'apparence
**qualifie** le style d'un widget, alors qu'une cible **décide si le widget existe**. Le premier choisit des couleurs, le
second monte ou non un sous-arbre entier. Même graphie, on croirait qu'ils se combinent de la même façon.

Et un attribut marche sur les conteneurs sans rien ajouter : `platform = Mobile` sur une `VBox` écarte la boîte **et**
sa descendance, parce que le monteur ne descend pas dans ce qu'il ne monte pas.

## Le silence est compté

Un document peut devenir vide sans être faux : écris `platform = Mobile` partout et, sur un PC, tu obtiens une fenêtre
vide sans aucun message, parce que rien n'est invalide. Le rapport du monteur compte donc `ecartesParPlateforme`, à
côté des widgets invisibles : sans ce chiffre, « mon interface a disparu » se cherche à la main.

Un nom de cible inconnu n'écarte pas : `platform = Mobil` (faute de frappe) ne fait pas disparaître le panneau. Le mot
inconnu est compté (`ciblesInconnues`) et le widget est **monté**. C'est l'inverse d'un rôle inconnu, qui fait refuser
tout le document, et la différence se justifie : un rôle inconnu rend le document inmontable, une cible inconnue
laisse un document montable dont une intention est perdue.

## Avec le responsif

Le responsif ne change pas : `sizeRel`, `minSize`, `maxSize` adaptent la **taille** à la fenêtre ; `platform` choisit
la **structure**. Les deux se composent, par exemple une `VBox` mobile dont les enfants font `sizeRel = (1, 0)`.
