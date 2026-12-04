---
titre: Unkeny : essayer chaque fonction, en Blueprint et dans les quatre langages de script
resume: Le guide d'essai d'Unkeny fait jouer chaque fonction de la même façon en Blueprint, en C++, en Lua, en Python, en C# et en AngelScript, avec le script complet, ce qu'on doit voir, et un banc de l'éditeur qui prouve chaque essai.
ordre: 39
cles: unkeny guide essai tester blueprint lua python c# angelscript c++ scripts texte banc banc-guide événements champs hasard balayage scènes transitions caméras 2.5d miroir dash fantôme traînée lancer sur
---

# Unkeny : essayer chaque fonction, en Blueprint et en scripts texte

## À quoi il sert

Le **guide d'essai** prend les fonctions d'Unkeny une par une et les fait essayer **de six façons** : en Blueprint, pas
à pas (quel nœud, où le trouver, comment le brancher), puis le même essai en C++, Lua, Python, C# et AngelScript, avec
le script complet. Chaque chapitre dit ce qu'on doit voir, et ce que cela veut dire si on ne le voit pas.

Rien n'y est promis sans preuve : le banc de l'éditeur `UnkenyEditor --banc-guide` joue **chaque essai du guide dans
les six façons** et vérifie le résultat sur la scène (positions, champs, caméras) et au Journal.

Le guide lui-même (les pas à pas, les scripts complets, les preuves) est livré à part, en Markdown, en HTML imprimable
et en PDF (`Guide_essai_Unkeny_02-12`), avec un dossier d'essai prêt à ouvrir : un `.bat` par chapitre, qui joue le
banc du chapitre puis ouvre l'éditeur sur sa scène, sur un profil à part. Après le banc, le `.bat` propose deux
choix : la **scène prête** (le script du chapitre déjà posé, dans le langage choisi : on appuie sur Jouer) ou la
scène **à faire soi-même**. Les scènes prêtes portent un autre nom (`G01_Evenements_pret_lua.nkscene`, les codes
`cpp`, `lua`, `py`, `cs`, `as`, `bp`) et ne remplacent jamais la scène qu'on modifie.

## Les chapitres

| Chapitre | Ce qu'il essaie | La page du manuel |
| --- | --- | --- |
| G01 | les événements : le début, une minuterie, la possession, une action (Sauter) | [les événements du jeu](@/manuel/engine/unkeny-evenements-du-jeu) |
| G02 | lire et écrire le champ d'un composant par son nom | [les événements du jeu](@/manuel/engine/unkeny-evenements-du-jeu) |
| G03 | le hasard qu'on peut rejouer (la graine) et le déplacement avec balayage | [les événements du jeu](@/manuel/engine/unkeny-evenements-du-jeu) |
| G04 | changer de scène | [les scènes](@/manuel/engine/unkeny-scenes) |
| G05 | une transition écrite par toi | [les scènes](@/manuel/engine/unkeny-scenes) |
| G06 | le script de scène, et l'héritage des Blueprints (Call Parent Event) | [les scènes](@/manuel/engine/unkeny-scenes) |
| G07 | les caméras : la principale, le refus, l'inclinaison, le glissement | [les caméras](@/manuel/engine/unkeny-cameras-2d), [dans les scripts](@/manuel/engine/unkeny-cameras-scripts) |
| G08 | la 2.5D : un pion qui saute | [la 2.5D](@/manuel/engine/unkeny-2-5d) |
| G09 | le miroir : se tourner du côté où l'on va | [le miroir](@/manuel/engine/unkeny-miroir-et-mobile) |
| G10 | Dash, Fantôme et Traînée | [les capacités](@/manuel/engine/unkeny-capacites-2d) |
| G11 | Lancer sur un téléphone, un émulateur ou le navigateur | [Lancer sur](@/manuel/engine/unkeny-lancer-sur) |
| G12 | Jouer et Simuler : le monde qui avance sans pion, l'arrêt qui rend la scène, le passage de l'un à l'autre | [Jouer et Simuler](@/manuel/engine/unkeny-jouer-et-simuler) |

## Les scripts texte, dans l'éditeur

Depuis le 2 décembre 2026, l'éditeur **joue les scripts texte en Jouer** : au relevé, il charge les `.lua`, `.py`,
`.cs` et `.as` du Contenu, comme le jeu exporté. Le banc du guide le prouve par sa contre-épreuve : quand ce relevé
est empêché (`NK_WS_MUTATION=sc9_editeur_sans_texte`), tous les essais en texte rougissent, et ceux en C++ et en
Blueprint restent verts.

Les noms sont les mêmes dans les cinq langages (`BeforeFirstFrame`, `WhenTimerFires`, `Print`, `SetTimer`...). En
Blueprint, le titre du nœud est ce nom coupé en mots : `BeforeFirstFrame` devient **Before First Frame**.

## Le banc

```text
UnkenyEditor --banc-guide
```

Il se lance depuis la racine du dépôt, sans fenêtre (`NK_FENETRE_CACHEE=1`), avec un profil à part
(`NK_UNKENY_DOSSIER_UTILISATEUR`). Ses variables :

| Variable | Ce qu'elle fait |
| --- | --- |
| `NK_GUIDE_ESSAIS` | le dossier d'essai : ses scripts dans `scripts\` ; le banc y écrit le projet `Projet\` (scènes, scripts, Blueprints) |
| `NK_GUIDE_CHAPITRE` | `G03` pour un seul chapitre |
| `NK_GUIDE_NOEUDS=1` | écrit le titre et la catégorie de chaque nœud Blueprint, tels que l'éditeur les affiche |
| `NK_WS_MUTATION=guide-sans-script` | la contre-épreuve : aucun script n'est posé, tout doit rougir |
| `NK_WS_MUTATION=guide-pret-sans-script` | la contre-épreuve des scènes prêtes : enregistrées avant la pose du script, chaque ligne doit rougir |

Chaque course enregistre aussi la **scène prête** du chapitre et de son langage, puis l'ouvre depuis son fichier et la
rejoue sans rien poser : la ligne n'est `[OK]` que si le résultat du chapitre y est aussi (« scene prete ... : OK »).
G12 (Jouer et Simuler) est une seule course, en Lua.

Une ligne par chapitre et par langage : `[OK]`, `[ECHEC]` (avec `pourquoi :` et `chargement refuse :`), ou
`INDETERMINE (Mono absent)` pour le C# sur une machine sans Mono. Le code de sortie vaut 0 quand tout ce que le guide
promet tient. Le 2 décembre 2026 : 60 essais réussis sur 60 ; sans script, 60 échecs sur 60.

## Ce qui reste solide

- Le banc ne charge pas les scripts texte lui-même : il passe par le relevé de l'éditeur, celui du Jouer.
- Les Blueprints du guide sont faits nœud par nœud comme le guide les décrit, puis enregistrés et compilés par
  l'éditeur : un nœud qui changerait de nom ou de broche fait échouer le banc, qui nomme le Blueprint touché.
- Le hasard est vérifié dans les six langages : avec la même graine, le même tirage partout.
