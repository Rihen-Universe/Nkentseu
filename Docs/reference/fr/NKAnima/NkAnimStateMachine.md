---
classe: NkAnimStateMachine
---
# NkAnimStateMachine

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

La machine à états hiérarchique d'animation : des états feuilles (un clip, un arbre de mélange ou rien) rangés dans des
sous-machines, reliés par des transitions dont les conditions lisent des paramètres partagés par tous les niveaux.

## Description

**Les états.** Une feuille porte un clip, un arbre de mélange 1D ou 2D, ou rien : un état vide sert quand le
consommateur lit l'étiquette de l'état (`SetStateTag`), par exemple l'indice d'un clip de sprite à jouer. Une
sous-machine contient d'autres états et entre par son état d'entrée : le premier ajouté, ou celui de
`SetEntryState`. Les indices sont globaux : une seule numérotation pour tous les niveaux. La racine n'est pas un état :
`NK_ROOT` (-1) la désigne partout où un parent ou une portée est attendu. La profondeur est bornée à `NK_MAX_DEPTH`
(8), pour que l'état d'exécution reste une valeur de taille fixe.

**Les poses ne viennent que des feuilles.** Une transition vers une sous-machine descend jusqu'à sa feuille d'entrée,
et le fondu se fait entre feuilles, quel que soit leur niveau. Il est local par os (translation, rotation et échelle
mélangées, puis une seule FK : juste sur les rotations) quand les deux feuilles exposent leur pose locale sur le même
squelette ; sinon, il mélange les matrices finales, ce qui ne convient qu'à des fondus courts.

**Les paramètres.** Booléens, flottants et déclencheurs, partagés par tous les niveaux. Un même nom peut exister dans
plusieurs genres : ce sont des paramètres distincts. Un déclencheur reste posé jusqu'à ce qu'une transition le
consomme : posé pendant un fondu, il tire à la fin du fondu. `ShareParametersWith` relie deux machines d'un même
personnage (haut du corps et locomotion) ; un déclencheur partagé est consommé par la première machine qui tire dessus.

**Les transitions.** Une transition porte zéro, une ou plusieurs conditions, qui doivent toutes tenir (ET) ; pour un
OU, on pose deux transitions. Sans condition, elle tire dès que son état source est actif. Son état source peut être
une sous-machine : elle tient tant que la feuille courante est dedans. Une transition « depuis n'importe quel état »
a une portée (`AddAnyStateTransition`) : elle s'applique tant que la feuille courante est dans cette portée.

## L'ordre de choix

À chaque `Update`, hors fondu, on retient les transitions applicables : celles dont l'état source est sur le chemin
actif (la feuille courante ou l'un de ses ancêtres), et celles « depuis n'importe quel état » dont la portée est sur
ce chemin, dont la cible n'est pas déjà active et dont toutes les conditions tiennent. Parmi elles :

1. la plus haute `priority` ;
2. à priorité égale, le niveau le plus englobant (quitter « Sol » l'emporte sur passer de « repos » à « marche » à
   l'intérieur) ;
3. à égalité encore, la première ajoutée.

L'API plate (tout à la racine, priorité 0) tombe ainsi sur sa règle d'origine : la première transition vraie dans
l'ordre d'ajout.

## Le temps dans un état

`NK_CondKind_Time_In_State` et `GetTimeInState` comptent depuis le début du clip de l'état, fondu d'entrée compris :
un seuil de 1,4 s part quand le clip a joué 1,4 s. Avant le 10/12/2026, le compte partait de la fin du fondu
d'entrée ; la mutation de banc `NK_AnimStateMachineMutation_Exit_From_Fade_End` remet cet ancien contrat.

## Définition et exécution

La définition (états, transitions, paramètres) est séparée de l'exécution (`NkRuntime`) : tout ce qui change pendant
`Update`, dans une valeur de taille fixe copiable bit à bit. Une même définition peut donc faire tourner plusieurs
personnages, l'exécution de chacun rangée à part, et une partie se sauvegarde. Les paramètres ne sont pas dans
`NkRuntime` (le consommateur les tient), ni l'horloge des arbres de mélange. `SetRuntime` d'un indice hors bornes
fait repartir la machine de son entrée.

## Le fichier .nkanimctl

La machine a son format, reconnu à son magic `NKAC` : section `HFSM` (états, hiérarchie, entrées, étiquettes,
paramètres et leurs défauts, transitions et conditions), section `FADE` (courbes des fondus), section `GRPH` (la
place des états dans l'éditeur, sautée par un lecteur qui ne la connaît pas). Les clips et les arbres sont désignés
par leur nom : le `NkResolver` passé à `LoadBinary` les retrouve ; un nom non résolu laisse l'état vide, et le
journal le dit. `LoadBinary` relit aussi l'ancien `.nkanim` v3 ; il refuse un `.nkanim` v1 ou v2, qui est un clip.

## Fil d'exécution et mémoire

Non synchronisée : une machine par fil. Elle ne possède ni les clips ni les arbres de mélange, qui doivent vivre plus
longtemps qu'elle.
