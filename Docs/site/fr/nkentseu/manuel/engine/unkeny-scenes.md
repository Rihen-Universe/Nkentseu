---
titre: Unkeny : changer de scène en jeu
resume: Comment un script d'Unkeny (C++ ou Blueprint) charge une autre scène pendant la partie, comment le nom de la scène est trouvé, ce qui se passe quand deux scripts le demandent dans la même image, et comment le jeu construit emporte toutes tes scènes.
ordre: 50
menu: Changer de scène
rubrique: scene
cles: unkeny scène scene niveau level open level loadscene charger changer jeu construit joueur apk
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle du guide d'essai (07/12/2026). Anciennes figures, retirées de l'affichage, fichiers gardés :
- ![Animation : de la scène « Forêt » à la scène « Grotte » par un fondu au noir.](images/unkeny-scenes-transition.svg)
  Raison : un schéma en tête de page, qui ne montre pas l'interface.
-->

## Passer d'une scène à l'autre

Cette page t'apprend à changer de **scène** (un niveau du jeu : le menu, la forêt, la grotte) en pleine partie. Tu apprends aussi à donner à une scène un script à elle.

Un script demande la scène suivante, et Unkeny la charge juste après l'image en cours.

**Pas 1.** Range tes scènes dans le dossier **Contenu** (le dossier de ton projet, où vivent tes fichiers), sous-dossier `Scenes`. Elles y sont déjà si tu les as enregistrées depuis l'éditeur.

![Le Contenu ouvert sur le dossier Scenes, qui range les scènes du projet.](images/unkeny-scenes-p2-dossier-scenes.webp)

**Pas 2.** Dans un script **Blueprint** (un script fait de blocs reliés), pose le bloc **Charger la scène (Open Level)**. Écris le nom de la scène, par exemple `Niveau2`. En C++, écris `LoadScene("Niveau2")`.

Unkeny cherche d'abord `Contenu/Scenes/Niveau2.nkscene`. Si deux scènes ont le même nom, écris le chemin complet. Si le nom est faux, la partie continue, et le **Journal** (la liste des messages de l'éditeur) dit pourquoi.

## Habiller le passage

Une **transition** est un effet entre deux scènes, comme un fondu au noir. Pose le bloc **Charger la scène avec une transition (Open Level)**, ou écris `LoadScene("Niveau2", "cpp:Unkeny.FadeToBlack", 0.5f)`. Le dernier nombre est la durée en secondes.

Unkeny en livre cinq : la coupure, le fondu au noir, le fondu enchaîné, le volet et le glissement.

## Un script pour toute la scène

Une scène peut avoir son propre script. Il garde ce qui appartient à tout le niveau : le score, le chrono, la règle de victoire.

**Pas 1.** Clique sur l'onglet **Monde** (les réglages de toute la scène) des **Détails** (le panneau de droite).

**Pas 2.** Dans la carte **Script de la scène**, choisis ton script dans le champ **Script**. Vide, la scène n'a pas de script.

![L'onglet Monde, avec la carte « Script de la scène » encadrée : son champ « Script » vaut « (aucun) ».](images/unkeny-scenes-p1-script-de-scene.webp)

Ce geste s'annule avec Ctrl+Z.

## Bon à savoir

Quand tu cliques sur Arrêter, l'éditeur te rend la scène que tu éditais, même si la partie a changé de scène. Quand tu construis le jeu, toutes les scènes du Contenu partent avec lui.

## Pour aller plus loin

- **Écrire ta transition** : une classe de script qui reçoit WhenTransitionStarts, WhileTransitionRuns, WhenSceneLoaded et WhenTransitionEnds, et dessine avec `DrawScreenRectangle`, `DrawScreenLabel` et `DrawDepartureImage`.
- **Trouver le script de la scène** depuis un autre script : `SceneScript()` et `SceneScriptAs<MonNiveau>()` en C++, le nœud **Get Scene Script** en Blueprint.
- **L'héritage** : un Blueprint peut avoir un parent (autre Blueprint ou classe C++), redéfinir ses fonctions et appeler son événement avec **Call Parent Event**.
- **Le nom d'une scène** : un nom court, un chemin du Contenu ; un chemin absolu ou un `..` est refusé ; la casse compte.
- **Le hasard et le balayage** : `Random()`, `RandomRange(min, max)`, `SetRandomSeed(graine)` et `SweepBy(delta, &résultat)`, qui arrête un objet rapide au premier mur.
- **L'exemple** : `UnkenyEditor --exemple-scenes=MonDossier` écrit un projet de deux scènes avec deux transitions et un niveau hérité.
- **Les preuves** : le banc `--banc-scenes` de l'éditeur et le vrai `UnkenyPlayer`.
