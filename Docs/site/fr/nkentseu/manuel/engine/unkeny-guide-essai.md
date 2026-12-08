---
titre: Unkeny : essayer chaque fonction, en Blueprint et dans les cinq langages de script
resume: Le guide d'essai d'Unkeny fait jouer chaque fonction de la même façon en Blueprint, en C++, en Lua, en Python, en C# et en AngelScript, avec le script complet, ce qu'on doit voir, et un banc de l'éditeur qui prouve chaque essai.
ordre: 39
menu: Guide d'essai
rubrique: demarrer
cles: unkeny guide essai tester blueprint lua python c# angelscript c++ scripts texte banc banc-guide événements champs hasard balayage scènes transitions caméras 2.5d miroir dash fantôme traînée lancer sur
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page modèle des illustrations (07/12/2026) : de vraies captures de l'éditeur, chacune juste après la phrase qu'elle
montre, sa légende dessous. Les anciennes figures sont retirées de l'affichage ; leurs fichiers restent dans images/ :
- ![Le parcours d'essai : ouvre le projet d'essai, choisis un objet, ajoute un script, clique sur Jouer, regarde le résultat.](images/unkeny-guide-essai-parcours.svg)
  Raison : un schéma en tête de page, qui ne montre pas l'interface.
- ![L'éditeur d'Unkeny sur la scène d'essai : les objets à gauche (Outliner), la scène au centre, le panneau Contenu en bas.](images/unkeny-guide-essai-editeur.webp)
  Raison : en tête de page, loin du texte qu'elle montre ; remplacée par la scène prête G01 (figure après le guide).
- ![Un graphe Blueprint animé : l'événement « à chaque image » déclenche « Déplacer l'objet », nourri par la valeur de l'axe horizontal.](images/unkeny-guide-essai-blueprint.svg)
  Raison : ses nœuds (« à chaque image », « Déplacer l'objet ») ne sont pas ceux du guide.
- ![Un vrai graphe Blueprint dans l'éditeur (le jeu UKBlob) : « Before First Frame » déclenche « Set blobX » puis « Set blobY », nourris par « Find Entity By Name », « Get Position » et « Break Vec2 ».](images/unkeny-guide-essai-blueprint-capture.webp)
  Raison : le graphe d'UKBlob, pas un Blueprint du guide ; remplacé par le Blueprint G01_Evenements.
- ![La scène prête G01_Evenements_pret_lua : Joueur choisi dans l'Outliner, son script G01_Evenements (Lua) dans Détails, Scripts, et le bouton Jouer.](images/unkeny-guide-essai-f1-scene-prete.webp)
  Raison : 1280 px de large, réduite de moitié dans la colonne, ses libellés ne se lisaient plus ; coupée en deux figures (f1a, f1b).
- ![Le Journal pendant Jouer : les lignes écrites par Print depuis le script Lua de Joueur.](images/unkeny-guide-essai-f3-journal-jouer.webp)
  Raison : 760 px de large, un peu petite dans la colonne ; remplacée par un recadrage de 420 px (f3-journal-court).
-->

## À quoi ça sert

Le **guide d'essai** te fait essayer les fonctions d'Unkeny une par une. Chaque essai se fait de six façons. La première est le Blueprint (des blocs reliés par des fils). Les cinq autres sont des langages de script (de petits programmes écrits en texte) : C++, Lua, Python, C# et AngelScript.

Pour chaque essai, le guide dit ce que tu dois voir à l'écran. Rien n'est promis sans preuve : un banc (un test automatique) joue chaque essai et vérifie le résultat.

## Essayer en trois pas

**Pas 1.** Ouvre le dossier d'essai et lance le `.bat` de ton chapitre. Choisis ensuite la **scène prête** : le script est déjà posé, dans le langage choisi.

L'autre choix est de tout faire toi-même. Une scène prête porte un autre nom (`G01_Evenements_pret_lua.nkscene`) et ne remplace jamais la scène que tu modifies.

**Pas 2.** Appuie sur **Jouer**, le triangle vert en haut. Sa bulle dit « Jouer la scène ». À gauche, l'Outliner (la liste des objets de la scène) montre Cible, Pion et Joueur.

![La barre du haut : le bouton Jouer, encadré, avec sa bulle « Jouer la scène », et l'Outliner qui liste Cible, Pion et Joueur.](images/unkeny-guide-essai-f1a-barre-jouer.webp)

**Pas 3.** Choisis **Joueur** dans l'Outliner. Dans le panneau Détails, ouvre Scripts : tu y vois le script posé, `G01_Evenements`, en Lua.

![Le panneau Détails de Joueur : dans Scripts, le script « 1. G01_Evenements » en Lua, encadré.](images/unkeny-guide-essai-f1b-details-script.webp)

## Où sont les scripts

Les scripts texte (`.lua`, `.py`, `.cs`, `.as`) sont dans le panneau Contenu, qui liste les fichiers du projet, dans le dossier Scripts. Quand tu appuies sur Jouer, l'éditeur les charge.

![Le panneau Contenu, dossier Scripts, filtré sur G01 : le même essai en AngelScript, C++, C#, Lua, Blueprint et Python.](images/unkeny-guide-essai-f2-contenu-scripts.webp)

Un script peut écrire un message avec `Print` (écrire). Ce message arrive dans l'onglet Journal (la liste des messages), en bas de l'éditeur, après le nom de l'objet.

![Le Journal pendant Jouer : les lignes écrites par Print depuis le script Lua de Joueur, dont « G01 minuterie bip ».](images/unkeny-guide-essai-f3-journal-court.webp)

## Les mêmes noms partout

Les noms sont les mêmes dans les cinq langages. `BeforeFirstFrame` veut dire « au tout début du jeu ». `WhenTimerFires` veut dire « quand la minuterie sonne ». `SetTimer` lance une minuterie.

En Blueprint, le titre d'un nœud est ce nom coupé en mots. `BeforeFirstFrame` devient **Before First Frame**. `Print` est **Print String**, et `SetTimer` est **Set Timer By Name**.

![Le Blueprint G01_Evenements du guide : Before First Frame lance Set Timer By Name, puis When Timer Fires lance Print String.](images/unkeny-guide-essai-f4-blueprint-g01.webp)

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

## Pour aller plus loin

Tout ce qui suit sert à vérifier le guide, pas à l'essayer.

Le banc se lance depuis la racine du dépôt, sans fenêtre (`NK_FENETRE_CACHEE=1`) et avec un profil à part (`NK_UNKENY_DOSSIER_UTILISATEUR`) :

```text
UnkenyEditor --banc-guide
```

| Variable | Ce qu'elle fait |
| --- | --- |
| `NK_GUIDE_ESSAIS` | le dossier d'essai ; le banc y écrit le projet `Projet\` |
| `NK_GUIDE_CHAPITRE` | `G03` pour un seul chapitre |
| `NK_GUIDE_NOEUDS=1` | écrit le titre et la catégorie de chaque nœud Blueprint, tels que l'éditeur les affiche |
| `NK_WS_MUTATION=guide-sans-script` | la contre-épreuve : aucun script n'est posé, tout doit rougir |
| `NK_WS_MUTATION=guide-pret-sans-script` | la contre-épreuve des scènes prêtes : enregistrées avant la pose du script, chaque ligne doit rougir |
| `NK_WS_MUTATION=sc9_editeur_sans_texte` | le relevé des scripts texte est empêché : les essais en texte rougissent, ceux en C++ et en Blueprint restent verts |

- Chaque course enregistre la scène prête du chapitre, l'ouvre depuis son fichier et la rejoue sans rien poser. La ligne n'est `[OK]` que si le résultat du chapitre y est aussi.
- Une ligne par chapitre et par langage : `[OK]`, `[ECHEC]` (avec `pourquoi :` et `chargement refuse :`), ou `INDETERMINE (Mono absent)` pour le C# sans Mono.
- G12 (Jouer et Simuler) est une seule course, en Lua.
- Le code de sortie vaut 0 quand tout ce que le guide promet tient. Le 2 décembre 2026 : 60 essais réussis sur 60 ; sans script, 60 échecs sur 60.
- Les Blueprints du guide sont faits nœud par nœud, puis enregistrés et compilés par l'éditeur. Un nœud qui change de nom ou de broche fait échouer le banc.
- Le hasard est vérifié dans les six langages : avec la même graine, le même tirage partout.
