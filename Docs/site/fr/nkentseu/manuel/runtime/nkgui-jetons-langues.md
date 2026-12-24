---
titre: NKGui : les jetons de thème et les langues
resume: Un document .nkgui écrit ses couleurs en jetons @nom, résolus au moment de la lecture de la couleur, donc un thème se change pendant que l'application tourne. Le multilingue donne un texte par clé dans la langue courante, à chaud, avec un repli sur la clé ; chaque application pose ses tables.
ordre: 72
versions: dev
cles: nkgui jeton theme couleur @nom resolution langue multilingue traduction cle i18n surcharge repli a chaud table
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Les jetons de couleur `@nom`

Rodolf, le 27/09/2026 : « on peut définir pour chaque application créée un système de thème, donc l'utilisateur décide
lui-même de définir le thème de son application ». Les spécifications d'interface demandent la même chose : toutes les
couleurs viennent de jetons de thème, aucune couleur en dur hors des jetons d'information.

### Pourquoi la résolution n'est pas une passe sur l'archive

Les deux passes d'avant-montage, `include` et `component`, **réécrivent** l'archive. La tentation était d'en écrire
une troisième qui remplace `@info.ecrit` par `#F79A28`. Elle aurait détruit ce qu'elle sert :

- un document réécrit après cette passe porterait la **couleur** et non le **jeton** ; le fichier perdrait son thème à
  la première sauvegarde. Le jeton est la valeur que le document déclare ; c'est le thème qui est l'information de
  second ordre ;
- un thème se change **pendant que l'application tourne**. Avec une passe, il faudrait relire le document à chaque
  changement. Ici, tu reposes la table et l'image suivante peint le nouveau thème.

La résolution vit donc dans **la lecture de la couleur**, et dans une seule.

### Une seule porte pour lire une couleur

Mesure du 27/09 : deux fonctions lisaient la même syntaxe de couleur, indépendamment (`NkGuiCouleur` pour le monteur,
`NkGuiCouleurDepuisLexeme` pour l'exécution). Elles s'accordaient, sans que rien ne les y oblige. Ajouter `@nom` aux
deux aurait doublé la divergence : la seconde est devenue un renvoi vers la première. Deux analyseurs du même texte
finissent par ne plus être d'accord sur ce qu'il dit.

## Les langues

`NkGuiLangues.h` est le mécanisme multilingue de la famille : une clé donne un texte, dans la langue courante, à chaud.
Il vient de NKCode et a été descendu dans NKGui le 27/09, sur décision de Rodolf : « vu que NKUIDesign doit aussi
utiliser le multilingue, il sera le premier à recevoir le fait de décentrer donc ce système dans NKGui ».

Ce qui était déjà juste dans NKCode est gardé tel quel :

- l'indexation **par clé** (`sb.main`), jamais par le texte affiché ;
- la bascule **à chaud**, sans redémarrage ;
- la priorité : surcharge, puis table de l'application, puis anglais, puis la clé elle-même ;
- le repli sur la **clé** plutôt que sur une chaîne vide : un libellé manquant affiche `sb.main`, ce qui est laid et se
  corrige ; une chaîne vide affiche un bouton sans texte, ce qui ne se remarque pas.

Au 27/09, NKCode comptait 8 langues (dont le Ghɔmáláʼ), environ 1 500 entrées et 800 appels : un mécanisme éprouvé,
qui était seulement au mauvais étage.

### Ce qui reste dehors

NKCode chargeait des fichiers `.lang` ; il faut pour cela NKFileSystem, que NKGui n'a pas. Le partage est donc :

- **NKGui** : les langues, les tables, la recherche et les surcharges **en mémoire**, sans lecture de fichier ;
- **l'hôte** : il lit les `.lang` et pousse les surcharges par `NkGuiSurcharger`.

### Chaque application pose sa table

Les entrées de NKCode sont les libellés de NKCode ; NKUIDesign aura les siens. Les coudre dans NKGui ferait grossir le
noyau à chaque application, et les clés finiraient par se marcher dessus. Chaque application **pose** donc sa table,
comme elle pose ses actions, ses zones, ses jetons, ses icônes et ses écouteurs.

Plusieurs tables peuvent coexister (le commun de la famille et celle de l'application). La recherche les parcourt dans
l'ordre de pose, et la **première** qui répond gagne : une application peut redéfinir une clé commune sans toucher au
commun.
