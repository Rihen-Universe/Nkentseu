---
titre: Unkeny : les scripts dans l'éditeur (ouvrir, glisser, choisir)
resume: Ouvrir un script dans NKCode sans jamais lancer deux NKCode pour le même projet, glisser un script du Contenu sur une entité, choisir dans une liste « Ajouter un script » bornée et filtrée, et reconnaître les scripts dans le Contenu. Compiler un Blueprint (F5, sans écrire) et l'enregistrer (Ctrl+S), même en erreur.
ordre: 46
cles: unkeny éditeur script nkcode instance unique tube ouvrir glisser déposer entité outliner ajouter un script filtre défilement contenu type lua python cs angelscript cpp blueprint compiler enregistrer f5 ctrl+s erreur fermer non enregistré
---

# Les scripts dans l'éditeur

Unkeny prend six façons d'écrire un script : le C++ (`.cpp`, `.h`, `.hpp`), le Lua (`.lua`), le Python (`.py`), le C#
(`.cs`), l'AngelScript (`.as`) et le Blueprint (`.nkbp`). Les cinq premiers sont des fichiers texte ; le Blueprint se
dessine dans l'éditeur de graphes. Cette page dit comment l'éditeur les ouvre, les pose sur une entité et les montre.

## Ouvrir un script dans NKCode, une seule fois par projet

Un double-clic sur un script texte du Contenu (ou « Ouvrir » dans les Détails) l'ouvre dans NKCode, sur le workspace
du projet. NKCode garde **une fenêtre par projet** :

- **NKCode a déjà le projet ouvert** : le script lui est envoyé. Il s'ouvre dans cette fenêtre, à la bonne ligne, et
  la fenêtre passe au premier plan. Aucun NKCode de plus n'est lancé.
- **Un NKCode lancé par l'éditeur pour ce projet démarre encore** : l'éditeur ne le relance pas. Le script attend, et
  part dès que NKCode est prêt. Deux doubles-clics rapides ne font donc jamais deux fenêtres. Le même script demandé
  plusieurs fois n'est ouvert qu'une fois.
- **Aucun NKCode sur ce projet** : l'éditeur le lance, une fois.

Un autre projet a son propre NKCode. Si un NKCode n'accepte rien en 20 secondes (une version d'avant la 1.7.2, qui ne
sait pas recevoir un fichier), le script s'ouvre comme avant, par un nouveau lancement, et le Journal le dit.

Comment ça marche : chaque fenêtre de NKCode qui a un dossier ouvert écoute sur un tube nommé propre à ce dossier
(`Applications/NKCode/src/NKCode/Shell/NkInstanceUnique.h`). L'éditeur calcule le même nom et lui écrit la demande
(`Applications/UnkenyEditor/src/Script/NkEditeurNKCodeUnique.h`). Les envois se font sans jamais bloquer l'image de
l'éditeur.

Le banc : `UnkenyEditor --banc-nkcode-unique`, avec un NKCode de banc, sans fenêtre, sur un dossier personnel jetable
et un tube à lui (il ne parle jamais au NKCode de l'utilisateur). Deux puis dix ouvertures du même projet font un seul
lancement, un deuxième projet en fait un deuxième, 1 000 ouvertures n'en font aucun de plus, et aucune ouverture ne
bloque plus de 50 ms. Contre-épreuves : `NK_WS_MUTATION=nkcode-un-lancement-par-ouverture` (l'ancien geste) et
`nkcode-tube-faux` (le nom du tube ne s'accorde plus avec NKCode).

## Glisser un script sur une entité

Prends un script dans le Contenu et lâche-le **sur une entité** : sur elle dans la vue, ou sur sa ligne dans l'Outliner.
Il est posé exactement comme par « + Ajouter » des Détails : le même script, au même rang, et **une seule annulation**
(Ctrl+Z) le retire. Le Blueprint se glisse de la même façon.

Pendant que tu traînes, la cible s'éclaire (un cercle autour de l'entité dans la vue, le cadre de l'Outliner), et
l'étiquette sous le curseur dit ce qui va se passer : « script de « Porte » », « déjà posé sur cette entité », ou
« lâchez-le sur une entité ». Lâché dans le vide, rien n'est posé et la barre d'état le dit.

Le banc : `UnkenyEditor --banc-glisser-script`, sur la vraie trame de l'éditeur, avec une souris de banc (jamais la
vraie). Contre-épreuve : `NK_WS_MUTATION=depot-script-ignore`.

## La liste « Ajouter un script » des Détails

Sous les scripts déjà posés, les Détails proposent les scripts du projet. La liste a un **filtre** en tête (tape une
partie du nom : « porte », « .lua ») et ne montre que **8 rangées** à la fois, avec sa barre de défilement. La molette,
au-dessus de la liste, fait défiler la liste et pas les Détails. Les Détails ne s'allongent donc plus avec le nombre de
scripts du projet.

Le banc : `UnkenyEditor --banc-liste-scripts` (10, 100 et 1 000 scripts : la hauteur reste la même à partir de 8
rangées, et la molette atteint le dernier). Contre-épreuve : `NK_WS_MUTATION=liste-scripts-sans-borne`.

## Les scripts dans le Contenu

Dans le Contenu, les six façons ont le type « Script » : `.lua`, `.py`, `.cs`, `.as`, `.cpp`, `.h`, `.hpp` et `.nkbp`.
Contre-épreuve : `NK_WS_MUTATION=contenu-scripts-fichier` (le type « Fichier » d'avant pour `.as`, `.cs` et le C++).

## Compiler et Enregistrer un Blueprint

Comme dans Unreal, ce sont deux gestes différents.

- **Compiler** (le bouton à pastille, ou **F5**) vérifie le graphe, construit son module et l'applique tout de suite :
  au registre des scripts, aux instances de la scène et à la partie en cours (Jouer ou Simuler). Il **n'écrit pas** le
  fichier `.nkbp` : le Blueprint reste marqué « modifié » (le point de son onglet, la pastille de la disquette). Le
  message le dit : « Compilé (non enregistré) ».
- **Enregistrer** (la disquette, ou **Ctrl+S**) écrit le `.nkbp`. Si le graphe a changé depuis la dernière
  compilation, il compile d'abord ; sinon il écrit ce qui vient d'être compilé. Le message dit « Enregistré ».
- **Simuler** compile ce qu'on voit, sans écrire non plus.

Un Blueprint **en erreur** s'enregistre quand même : ton travail n'est jamais perdu. Le fichier garde le graphe tel
qu'il est, sans module (le jeu ne l'exécute pas), la pastille reste rouge et le message dit « Enregistré avec
erreurs : » suivi de l'erreur. Le rouvrir redonne le même graphe et la même erreur, avec le nœud fautif entouré.

**Fermer** un Blueprint qui n'est pas enregistré (la croix de son onglet, Ctrl+W ou son bouton Fermer) ouvre la boîte
« Enregistrer / Ne pas enregistrer / Annuler ». S'il a été compilé, la boîte le précise : la partie l'utilise déjà,
mais le disque ne l'a pas. « Ne pas enregistrer » ferme l'onglet et rend à la partie la version du disque. Quitter
l'éditeur pose la même question pour tous les Blueprints ouverts non enregistrés.

**Les enfants suivent la version compilée**, comme dans Unreal. Quand tu compiles (F5) un Blueprint parent, ses
Blueprints enfants (et petits-enfants) se recompilent tout de suite contre cette version, sans qu'aucun fichier ne
bouge : la partie en cours les joue avec le parent compilé. Poser ce parent depuis le Contenu pose aussi sa version
compilée (ses composants). « Ne pas enregistrer » à la fermeture du parent rend la version du disque au parent ET à
ses enfants. Le jeu exporté (Construire), lui, lit toujours la version enregistrée : un enfant que tu enregistres
pendant que son parent est compilé mais pas enregistré embarque le parent enregistré, pas le compilé.

Avant le 03/12/2026, Compiler écrivait aussi le fichier : les deux boutons faisaient la même chose, et fermer un
onglet modifié le fermait sans rien demander.

Le banc : `UnkenyEditor --banc-bp-enregistrer` (s0a à s0l ; `--banc-blueprint` le joue aussi). Il vérifie, par la
sonde du banc et jamais par la vraie souris, que F5 laisse le contenu et la date du `.nkbp` inchangés alors que la
partie en cours reçoit la nouvelle variable, que Ctrl+S écrit, qu'un Blueprint en erreur est écrit puis relu en
erreur, et que la fermeture demande. Contre-épreuves (`NK_WS_MUTATION=`) : `s0_compiler_ecrit`,
`s0_compiler_sans_registre`, `s0_enregistrer_n_ecrit_pas`, `s0_enregistrer_sans_compiler`,
`s0_enregistrer_toujours_compile`, `s0_fermer_sans_question`, `s0_erreur_refuse_ecrire`, `s0_oublier_garde_le_compile`, `s0_enfant_ne_suit_pas`, `s0_parent_du_disque`, `s0_enfant_garde_le_compile`, `s0_ecrire_avec_le_compile`, `s0_releve_sans_reappliquer`, `s0_poser_depuis_le_disque` ; chacune rougit son témoin.
