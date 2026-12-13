---
titre: Les réglages, les thèmes et les raccourcis clavier
resume: Où régler la langue, le thème, les chemins, Jenga, Git et tes comptes, comment changer l'apparence, et la liste des raccourcis clavier qu'il faut connaître.
ordre: 90
cles: réglages paramètres préférences langue thème accent police chemins jenga git comptes raccourcis clavier toolchain apparence menus visibles minimap zoom mode zen
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Ouvrir les réglages

![Le menu Fichier, avec l'entrée Préférences en bas.](images/reglages-menu.webp)

Sur l'image : **1** l'entrée **Préférences**, qui ouvre les réglages.

Il y a deux portes :

- le bouton **Réglages** de l'Accueil ;
- le menu **Fichier > Préférences**.

Les réglages se rangent en huit rubriques. **Échap** les referme.

| Rubrique | Ce que tu y règles |
|---|---|
| **Général** | La langue, les polices, la taille du texte, l'accueil au démarrage. |
| **Chemins** | Où vivent tes outils et tes workspaces. |
| **Jenga** | Le Jenga utilisé et ses options de construction. |
| **Thème** | L'apparence : thème, couleur d'accent, menus, panneau du bas, icônes. |
| **Toolchain** | Ce que Jenga a trouvé sur ta machine : compilateurs et plateformes. |
| **Git** | Ton nom et ton adresse pour les commits, et les réglages du panneau Git. |
| **Comptes** | Les comptes des IA et des services. Les clés vont dans le coffre de ton système, jamais en clair. |
| **Raccourcis** | Les raccourcis clavier de NKCode et les gestes de la souris. |

## Changer le thème

![La rubrique Thème des réglages, avec la liste des thèmes ouverte.](images/reglages-theme.webp)

Sur l'image : **1** les rubriques ; **2** la liste des thèmes ; **3** le bouton **Appliquer**.

Dans **Thème**, tu trouves les thèmes intégrés, clairs et sombres, puis ceux des extensions que tu as installées. Le choix s'applique tout de suite.

- La **couleur d'accent** colore les boutons pleins et les sélections. Tape-la en hexadécimal, par exemple `#3B82F6`.
- **Menus toujours visibles** garde la barre de menus affichée.
- **Panneau du bas sur toute la largeur** étend le terminal et la sortie sous les colonnes de côté ; sinon ils restent sous l'éditeur.
- Le jeu d'**icônes** suit le thème. D'autres thèmes s'installent depuis la vue **Extensions**. Voir [Les extensions et l'assistant IA](@/manuel/extensions-et-ia).

Le menu **Affichage** propose aussi **Thème…**, **Polices…** et **Langages…**, ainsi que :

| Entrée | Effet |
|---|---|
| **Minimap** | Montre ou cache la vue d'ensemble du fichier, à droite de l'éditeur. |
| **Onglets multi-rangées** | Range les onglets sur plusieurs lignes. |
| **Fil d'Ariane** | Montre le chemin du fichier au-dessus du texte. |
| **Retour à la ligne** (Alt+Z) | Coupe les longues lignes à la largeur de l'éditeur. |
| **Zoom avant**, **Zoom arrière**, **Réinitialiser le zoom** | Ctrl++, Ctrl+-, Ctrl+0. |
| **Réinitialiser la disposition** | Remet les panneaux à leur place d'origine. |

## Les raccourcis clavier

![Les raccourcis les plus utiles, tels que l'Accueil les montre.](images/raccourcis.webp)

Sur l'image : **1** le panneau des raccourcis de l'Accueil ; **2** chaque commande et sa combinaison.

La liste complète est dans **Aide > Référence des raccourcis**, et dans **Réglages > Raccourcis**. Voici ceux qu'il faut connaître en premier.

| Touches | Effet |
|---|---|
| **Ctrl+P** | La palette de commandes. |
| **Ctrl+K** | « Rechercher partout » : un fichier, un symbole, une commande. |
| **Ctrl+S**, **Ctrl+Maj+S** | Enregistrer, enregistrer sous. |
| **Ctrl+N** | Nouveau fichier. |
| **Ctrl+Z**, **Ctrl+Y** | Annuler, rétablir. |
| **Ctrl+F**, **Ctrl+H** | Chercher, remplacer dans le fichier. |
| **Ctrl+Maj+F**, **Ctrl+Maj+H** | Chercher, remplacer dans tout le workspace. |
| **Ctrl+G** | Aller à une ligne. |
| **F2** | Renommer le nom sous le curseur, dans tout le workspace. |
| **Ctrl+/** | Commenter ou décommenter la ligne. |
| **Ctrl+B** | Construire. |
| **Ctrl+R** | Démarrer. |
| **F5** | Déboguer. |
| **F9** | Poser ou retirer un point d'arrêt. |
| **F8**, **Maj+F8** | Problème suivant, précédent. |
| **Ctrl+Maj+A** | Ouvrir ou fermer l'assistant IA. |
| **Ctrl+Maj+N** | Nouvelle fenêtre. |
| **F1** | La documentation. |
| **Ctrl+Q** | Quitter. |
| **Échap** | Fermer ce qui est ouvert au-dessus : palette, bulle, boîte. |

### Sur l'Accueil

Quand l'Accueil est affiché, d'autres touches s'ajoutent.

| Touches | Effet |
|---|---|
| **Ctrl+N** | Nouveau workspace (ouvre l'assistant). |
| **Ctrl+O** | Ouvrir un workspace. |
| **Ctrl+Maj+O** | Ouvrir un dossier. |
| **Ctrl+G** | Cloner depuis Git. |
| **Ctrl+,** | Les réglages. |
| **Ctrl+1** à **Ctrl+6** | Aller à l'Accueil, à Ouvrir, à Nouveau workspace, à Cloner, aux Toolchains, aux Réglages. |
| **↑**, **↓**, **Entrée** | Parcourir les récents, ouvrir le récent choisi. |
| **Ctrl+F** | Filtrer les récents. |
| **Ctrl+P** | Épingler ou désépingler le récent choisi. |
| **Ctrl+Maj+C** | Copier le chemin du récent choisi. |

> [!note] Une même touche, deux sens
> Sur l'Accueil, **Ctrl+N**, **Ctrl+G** et **Ctrl+P** n'ont pas le sens qu'elles ont dans l'éditeur. Dès qu'un fichier est ouvert, ce sont les raccourcis de l'éditeur qui comptent.

## Les guides interactifs

Pour apprendre les gestes en les pratiquant, ouvre **Aide > Guides interactifs…** et lance le guide **Raccourcis clavier**. Il te fait taper chaque raccourci dans un fichier d'exercice, hors de ton projet : rien d'autre n'est touché.
