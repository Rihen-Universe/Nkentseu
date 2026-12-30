---
titre: Écrire du code : l'explorateur et l'éditeur
resume: Parcourir tes fichiers, écrire dans l'éditeur, les gestes de base, les lecteurs intégrés pour les images, les PDF, le Markdown, les tableaux et le JSON.
ordre: 30
cles: éditeur explorateur fichier onglet complétion commenter annuler renommer F2 gouttière point d'arrêt multi-curseur lecteur image pdf markdown csv json enregistrer
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## L'explorateur

Le bouton **Fichiers**, en haut de la colonne de gauche, montre l'arbre de ton workspace.

- Un clic sur un fichier l'ouvre dans un onglet. Un clic sur un dossier le déplie.
- Le **champ de filtre** garde les fichiers dont le nom contient ce que tu tapes. La croix efface le filtre.
- Les boutons de l'en-tête créent un **nouveau fichier** ou un **nouveau dossier** dans le dossier choisi : tu tapes le nom directement dans l'arbre, Entrée valide. Un autre bouton **replie tout**. Le menu à trois points ajoute un dossier au workspace, montre le fichier dans l'explorateur de ton système, ou actualise l'arbre.
- Le **clic droit** sur un élément propose de le renommer, de le supprimer, de copier son chemin, et ouvre sa fiche **Propriétés** (taille, dates, chemin).

## Les onglets et l'enregistrement

Chaque fichier ouvert a son onglet. Un point sur l'onglet dit que le fichier a des changements non enregistrés.

- **Ctrl+S** enregistre. **Ctrl+Maj+S** enregistre sous un autre nom.
- Le menu **Fichier > Enregistrement automatique** choisit entre **Désactivé** et **Après délai** (environ dix secondes).
- **Fichier > Rétablir le fichier** reprend la version du disque. Ctrl+Z peut revenir en arrière après.

## L'éditeur

![L'éditeur avec un fichier C++ ouvert : l'arbre, l'onglet, le chemin du fichier, les numéros de ligne, la minicarte et la ligne courante.](images/editeur.webp)

Sur l'image : **1** l'arbre des fichiers ; **2** l'onglet du fichier (le point dit qu'il n'est pas enregistré) ; **3** le chemin du fichier ; **4** les numéros de ligne (la gouttière) ; **5** la minicarte ; **6** la ligne courante.

Le curseur se pose où tu cliques. La coloration suit le langage du fichier. Les traits verticaux discrets sont les guides d'indentation, un par niveau.

| Geste | Touches |
|---|---|
| Début ou fin du fichier | Ctrl+Début, Ctrl+Fin |
| Annuler, rétablir | Ctrl+Z, Ctrl+Y (ou Ctrl+Maj+Z) |
| Dupliquer la ligne ou la sélection | Ctrl+D |
| Supprimer la ligne | Ctrl+Maj+K |
| Déplacer la ligne | Alt+↑, Alt+↓ |
| Dupliquer la ligne vers le haut ou le bas | Maj+Alt+↑, Maj+Alt+↓ |
| Insérer une ligne dessous, dessus | Ctrl+Entrée, Ctrl+Maj+Entrée |
| Sélectionner la ligne | Ctrl+L |
| Commenter la ligne | Ctrl+/ |
| Commenter un bloc | Ctrl+Maj+/ |
| Indenter, désindenter | Ctrl+], Ctrl+[ |
| Aller à une ligne | Ctrl+G, puis le numéro, puis Entrée |
| Renommer un nom dans tout le workspace | F2, le curseur sur le nom |
| Couper les longues lignes à la largeur de l'éditeur | Alt+Z |
| Agrandir ou réduire le texte de la zone sous la souris | Ctrl+molette, ou Ctrl++ et Ctrl+- |
| Replier tout, déplier tout | Ctrl+K puis Ctrl+0, Ctrl+K puis Ctrl+J |

Le menu **Édition** contient tous ces gestes, plus **Couper**, **Copier**, **Coller**, **Coller comme texte brut**, **Formater le document** et les **Snippets**.

### La complétion

**Ctrl+Espace** propose les mots du fichier et du projet. Les flèches choisissent, Tab ou Entrée acceptent, Échap ferme. La liste s'ouvre aussi toute seule pendant la frappe.

### Les serveurs de langage (à partir de la version 1.9.4)

Pour le C et le C++, NKCode se sert de clangd. Pour Python, Lua et les fichiers `.jenga`, il se sert du serveur de langage du langage, s'il est installé sur ta machine : `pyright` pour Python et Jenga (`npm install -g pyright`), `lua-language-server` pour Lua. NKCode n'installe rien lui-même.

- Le serveur part à la première ouverture d'un fichier du langage. Il souligne les erreurs, propose la complétion (**Ctrl+Espace**, et après un point), montre la carte au survol, et sert **Aller à la définition** (**F12**), **Aller aux références** (**Maj+F12**) et le renommage (**F2**).
- Les fichiers `.jenga` sont servis comme du Python, avec les types du dossier `.jenga-typings` de ton projet.
- Un serveur sans onglet de son langage pendant cinq minutes s'arrête. S'il prend trop de mémoire (1 Go, 512 Mo pour Lua), NKCode le relance et le dit.
- Un serveur absent est dit **une seule fois** dans la barre d'état et dans la Sortie, avec ce qu'il faut installer. L'édition continue sans lui : la coloration, la complétion par mots et le contrôle des scripts de NKCode restent là.

### Plusieurs curseurs

**Ctrl+Maj+D** ajoute un curseur sur l'occurrence suivante du mot, **Ctrl+Maj+L** sur toutes les occurrences. Une seule frappe les modifie toutes. Le sous-menu **Édition > Multi-curseur** ajoute aussi un curseur au-dessus ou en dessous.

### Deux groupes d'onglets côte à côte (à partir de la version 1.9.4)

**Affichage > Scinder l'éditeur** partage l'éditeur en deux groupes d'onglets. Le second s'ouvre avec une copie de l'onglet que tu regardais, au même endroit. Le même geste : **Ctrl+\\**, ou le bouton **Scinder** à droite de chaque barre d'onglets (à côté du ▾ et du +). Deux groupes au plus : une fois l'éditeur scindé, le bouton est grisé et sa bulle le dit. Sans vue scindée, tire un onglet jusqu'au bord droit de l'éditeur : la moitié droite s'éclaire, et l'onglet lâché là ouvre un groupe à droite.

- Chaque groupe a sa propre barre d'onglets et autant d'onglets que tu veux. L'Accueil, les images, les PDF, les aperçus et les lecteurs intégrés s'ouvrent dans l'un comme dans l'autre.
- Le groupe où tu tapes porte un filet de couleur au-dessus de sa barre, et son onglet au premier plan une pastille pleine ; celui de l'autre groupe n'a qu'une pastille en retrait. Un clic dans l'autre groupe lui donne le clavier.
- Dans un groupe étroit, l'Accueil se replie sur une colonne, sans défilement horizontal.
- Un fichier que tu ouvres (explorateur, recherche, aller à la définition) entre dans le groupe où tu tapes.
- Pour changer un onglet de groupe, tire-le sur l'autre groupe, ou fais un clic droit sur lui et choisis **Déplacer vers l'autre groupe**. Sans vue scindée, la même entrée s'appelle **Déplacer dans un nouveau groupe** : elle ouvre la vue scindée avec cet onglet à droite.
- Le même fichier dans les deux groupes, c'est un seul texte : ce que tu tapes d'un côté apparaît de l'autre. Chaque groupe garde son curseur et son défilement. Sa croix ne le ferme que dans son groupe.
- Fermer le dernier onglet d'un groupe ferme le groupe. **Affichage > Refermer la vue scindée** revient à un seul groupe, qui garde tous les onglets.
- La barre entre les deux groupes se tire à la souris pour élargir l'un ou l'autre.
- La disposition (les onglets de chaque groupe, celui où tu tapes) revient à la prochaine ouverture du dossier.

### La gouttière

À gauche du texte, la gouttière montre les numéros de ligne, les flèches pour **replier** un bloc, et la colonne des **points d'arrêt**. Un clic dans cette colonne, ou **F9**, pose un point d'arrêt sur la ligne. Voir [Construire et lancer](@/manuel/construire-et-lancer) pour déboguer.

### Les problèmes dans le code

![Un avertissement dans l'éditeur : la marque dans la gouttière, le mot souligné, le message en ligne et le compteur en haut à droite.](images/editeur-problemes.webp)

Sur l'image : **1** la marque dans la gouttière ; **2** le mot souligné ; **3** le message, écrit sur la ligne ; **4** le compteur d'avertissements.

Les erreurs et les avertissements de la dernière construction sont listés dans le panneau des problèmes. **F8** saute au problème suivant, **Maj+F8** au précédent. Le menu **Aller** propose aussi **Aller à la définition** et **Aller aux références** pour le nom sous le curseur.

## Les lecteurs intégrés

Un fichier qui n'est pas du texte s'ouvre dans son lecteur, sans quitter NKCode.

| Fichier | Ce que tu peux faire |
|---|---|
| Image (PNG, JPG, BMP, GIF, TGA…) | Zoomer à la molette, ajuster à la fenêtre, voir la taille réelle et les dimensions. |
| PDF | Tourner les pages, zoomer, chercher dans le texte. |
| Markdown (`.md`) | Lire le document mis en page : titres, listes, code, tableaux, formules, diagrammes. Un bouton de la barre passe à la source. |
| CSV, TSV | Lire des colonnes alignées, trier, chercher. |
| JSON | Plier et déplier l'arbre des valeurs, à côté du texte. |
| Audio, vidéo | Écouter ou regarder le fichier. |
| Tableau blanc (`.nktableau`) | Dessiner et noter des idées. |

Un fichier `.jenga` se lit de **quatre façons** : le **code**, le **graphe** des projets, l'**architecture** en couches, et la **configuration**. Dans la configuration, chaque champ réécrit directement le fichier.
