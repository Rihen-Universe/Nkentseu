---
titre: Ouvrir ou créer un projet
resume: L'Accueil de NKCode : créer un workspace, ouvrir un dossier, cloner un dépôt Git, essayer un exemple Jenga, retrouver tes projets récents.
ordre: 20
cles: workspace dossier ouvrir créer nouveau assistant jenga cloner git exemple récents épingler accueil premier projet console
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Les mots à connaître

- Un **workspace** est le dossier de ton projet, avec son fichier `.jenga`. Ce fichier décrit ce qu'on construit : les projets, les langages, les plateformes.
- Un **projet** est une chose à construire dans le workspace : un programme, une bibliothèque, un jeu. Un workspace peut en contenir plusieurs.
- **Jenga** lit le fichier `.jenga` et construit les projets. NKCode lui parle pour toi.

## L'Accueil

![L'Accueil avec ses cinq actions de démarrage numérotées, les raccourcis et les projets récents.](images/accueil.webp)

Sur l'image : **1** nouveau workspace Jenga ; **2** ouvrir un dossier ; **3** cloner un dépôt Git ; **4** ouvrir un exemple ; **5** rejoindre une session en direct ; **6** les raccourcis ; **7** les projets récents.

L'Accueil s'affiche au démarrage, et chaque fois qu'aucun fichier n'est ouvert. Il propose six actions.

| Action | Ce qu'elle fait |
|---|---|
| **Nouveau workspace Jenga…** | Ouvre l'assistant : tu choisis le langage, les plateformes et les configurations, puis NKCode crée le dossier. |
| **Guide** | Ouvre le sommaire des guides interactifs. |
| **Ouvrir un dossier…** | Ouvre un dossier qui contient déjà un fichier `.jenga`, ou n'importe quel dossier. |
| **Cloner un dépôt Git…** | Copie un dépôt (GitHub, GitLab ou autre) sur ton disque, puis l'ouvre. |
| **Ouvrir un exemple Jenga** | Copie un exemple livré avec Jenga dans le dossier de ton choix, puis l'ouvre. |
| **Rejoindre une session en direct…** | Te connecte au workspace d'un autre pour coder à plusieurs. |

Sous ces actions, la liste des **récents** garde les workspaces que tu as ouverts. Le champ du haut les filtre par nom ou par dossier. L'étoile épingle un workspace en tête de liste. Le menu à trois points, ou le clic droit, propose de le renommer, de copier son chemin ou de le retirer de la liste : le dossier, lui, reste sur ton disque.

## Créer ton premier projet

1. Clique sur **Nouveau workspace Jenga…**. L'assistant s'ouvre.
2. Donne un **nom** à ton projet. Juste à côté, l'**emplacement** dit où le dossier sera créé.
3. Laisse **Application console** choisie : c'est un programme avec sa fonction `main()`.
4. Clique sur **Créer le workspace**. NKCode écrit le dossier, son fichier `.jenga` et ce programme, puis l'ouvre.
5. Clique sur le marteau (**Construire**), puis sur le triangle vert (**Démarrer**). Voir [Construire et lancer](@/manuel/construire-et-lancer).

Le guide **Mon premier projet** (Aide > Guides interactifs…) te montre ces étapes à l'écran. Il ne crée rien : c'est toi qui cliques.

## Ouvrir un dossier

**Fichier > Ouvrir un dossier…** ouvre n'importe quel dossier. S'il contient un `.jenga`, NKCode lit ses projets avec Jenga et les met dans la barre du haut. S'il n'en contient pas, le dossier s'ouvre en **édition simple** : l'explorateur, l'éditeur, le terminal et Git marchent. Seuls les boutons de construction restent éteints, car il n'y a rien à construire. Si un fichier `.jenga` apparaît plus tard dans le dossier (tu l'as créé, ou Git l'a récupéré), NKCode le voit et allume les boutons tout seul.

Quand tu ouvres un dossier qui **contient** plusieurs workspaces sans en être un, NKCode les détecte dans ses sous-dossiers et te propose de choisir celui à ouvrir.

Si une fenêtre travaille déjà sur un dossier, NKCode demande si le nouveau dossier doit **remplacer** l'ancien dans cette fenêtre, ou s'ouvrir dans une **nouvelle fenêtre**.

Dans le menu **Fichier**, tu trouves aussi :

- **Ouvrir un fichier…** et **Ouvrir un workspace (.jenga)…** ;
- **Récemment ouverts** et **Effacer la liste** ;
- **Accueil**, qui ouvre l'onglet Accueil, ou le met au premier plan s'il est déjà ouvert (à partir de la version 1.9.4 ; avant, cette entrée s'appelait **Écran de démarrage…**). Il est aussi dans la palette de commandes : **Fichier : Accueil**. Quand l'éditeur est scindé, un Accueil fermé se rouvre dans le groupe où tu tapes, et un Accueil déjà ouvert dans l'autre groupe y prend le clavier ;
- **Nouveau fichier** et **Nouveau dossier**, qui créent dans le workspace ouvert.

## Cloner un dépôt

Clique sur **Cloner un dépôt Git…**, colle l'adresse du dépôt, choisis le dossier de destination. NKCode copie le dépôt avec Git, puis l'ouvre. L'outil Git doit être installé sur ta machine : voir [Terminal et Git](@/manuel/terminal-et-git).

## Les exemples Jenga

**Ouvrir un exemple Jenga** liste les exemples livrés avec Jenga : console, bibliothèques, Android, Web, fenêtre… Un champ filtre par nom, par plateforme ou par niveau. Choisis-en un : NKCode le copie dans le dossier que tu désignes, puis l'ouvre. Lire du code qui marche est le meilleur moyen d'apprendre.

## Les outils de l'Accueil

Sur l'Accueil, trois entrées t'aident à voir ce que Jenga a trouvé sur ta machine :

- **Toolchains** : les compilateurs détectés ;
- **Plateformes** : Windows, Linux, Android, Web ;
- **Réglages** : le thème, la langue, les chemins des outils, Git, tes comptes. Voir [Réglages et raccourcis](@/manuel/reglages-et-raccourcis).
