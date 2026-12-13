---
titre: La fenêtre de NKCode
resume: Un tour de la fenêtre : les menus, la recherche, les boutons de construction, l'explorateur, l'éditeur, l'assistant IA, le terminal et la barre d'état.
ordre: 15
cles: fenêtre interface menus barre outils explorateur éditeur terminal assistant bande panneau cible pilule ctrl k palette
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Le tour en une image

![La fenêtre de NKCode avec un workspace ouvert : menus et recherche en haut, explorateur à gauche, éditeur au centre, assistant IA à droite, terminal en bas.](images/fenetre.webp)

Sur l'image : **1** les menus et la recherche ; **2** la pilule de cible et les boutons de construction ; **3** les six vues de gauche ; **4** l'arbre des fichiers ; **5** l'éditeur ; **6** l'assistant IA ; **7** la bande des panneaux ; **8** le panneau du bas ; **9** la barre d'état.

## En haut

- **Les menus** : Fichier, Édition, Affichage, Aller, Exécuter, Déboguer, Git, IA, Outils, Fenêtre et Aide. Si tu ne les vois pas, clique sur l'icône à trois traits, en haut à gauche. Dans les réglages d'apparence, tu peux les garder toujours visibles. Une entrée grisée dit pourquoi elle l'est quand tu la survoles.
- **La barre « Rechercher partout… »** (Ctrl+K). Tape un nom de fichier, un symbole ou une commande, sans quitter le clavier.
- **La pilule de cible**. Elle dit ce que **Démarrer** va construire et lancer : quel projet, quelle plateforme, quelle configuration.
- **Les boutons de construction**, de gauche à droite : Démarrer (le triangle vert, Ctrl+R), Déboguer (F5), Construire (le marteau, Ctrl+B), Reconstruire tout, Nettoyer et Tests.

## À gauche : l'explorateur et ses vues

Six boutons changent la vue de gauche : les **fichiers**, la **recherche**, **Git**, les **projets Jenga**, les **extensions** et la **session en direct**. L'arbre des fichiers montre le dossier que tu as ouvert.

## Au centre : l'éditeur

Chaque fichier ouvert a son onglet. L'**Accueil** est un onglet comme les autres : il revient quand aucun fichier n'est ouvert. Un fichier qui n'est pas du texte s'ouvre dans son lecteur : image, PDF, Markdown, tableau CSV, JSON. Voir [Écrire du code](@/manuel/editer).

## À droite : l'assistant IA

Le panneau de l'assistant s'ouvre avec Ctrl+Maj+A. Voir [Extensions et assistant IA](@/manuel/extensions-et-ia).

## En bas : les panneaux

Une petite bande de boutons, tout à gauche du bas, ouvre un seul panneau à la fois :

- le **terminal** ;
- la **sortie**, où Jenga écrit ce qu'il compile et où ton programme écrit ce qu'il affiche ;
- les **problèmes**, la liste des erreurs et des avertissements de la dernière construction ;
- le **profilage**, qui montre ce que ton programme mesure pendant qu'il tourne.

Le bouton du terminal le replie quand tu veux plus de place pour le code, et le rouvre tel qu'il était.

## La barre d'état

Tout en bas, tu lis la version de NKCode, la version de Jenga utilisée, la configuration choisie, la ligne et la colonne du curseur, l'indentation, l'encodage du fichier et la fin de ligne. Deux boutons y vivent aussi : **Capture** photographie la fenêtre de NKCode, et **Direct** ouvre la diffusion et le travail à plusieurs.

## La palette de commandes

Ctrl+P ouvre la palette : toutes les commandes de NKCode, à chercher par leur nom. Échap la referme, comme presque tout ce qui s'ouvre par-dessus la fenêtre.

## Plusieurs fenêtres

Ctrl+Maj+N ouvre une autre fenêtre de NKCode, pour un autre workspace. Le menu **Fenêtre** propose aussi de sauvegarder et de restaurer la disposition des panneaux, ou de la réinitialiser.
