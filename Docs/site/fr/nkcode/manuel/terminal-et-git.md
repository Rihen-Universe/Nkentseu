---
titre: Le terminal et Git
resume: Le vrai terminal intégré, le panneau Git pour indexer, valider, tirer et pousser, l'historique, les branches, et le menu Git.
ordre: 50
cles: terminal powershell shell git commit pousser tirer branche historique conflit remisage dépôt init cloner différences menu git
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Le terminal

![Le panneau Terminal : l'onglet du shell, le bouton qui ouvre un nouveau terminal et la sortie de Jenga.](images/terminal.webp)

Sur l'image : **1** l'onglet du shell ; **2** le bouton **+**, pour un autre terminal ; **3** la sortie de la commande `jenga`.

Le terminal est un vrai terminal : **PowerShell** sous Windows, ton shell sous Linux et macOS. Il s'ouvre dans le dossier de ton workspace. Tape tes commandes comme ailleurs : `git`, `jenga`, tes programmes.

- Le bouton du terminal, dans la petite bande en bas à gauche, ouvre ou ferme le panneau. Quand tu le replies, un autre clic le rouvre tel qu'il était.
- Le **+** de l'onglet ouvre un autre terminal. La croix du terminal le ferme. Tu peux en avoir plusieurs.
- **Ctrl+molette** grossit ou réduit le texte du terminal seul, sans toucher à l'éditeur.
- La commande **Terminal : invite courte (masquer mes chemins) / complète**, dans la palette (Ctrl+P), raccourcit l'invite. C'est utile pour une capture ou une vidéo.

Les commandes de Jenga marchent dans ce terminal, même si tu n'as pas installé Jenga à part : NKCode apporte le sien.

Le programme que lance **Démarrer** n'écrit pas dans le terminal, mais dans le panneau **Sortie**. Voir [Construire et lancer](@/manuel/construire-et-lancer).

## Le panneau Git

![Le panneau Git : la branche, les boutons récupérer, tirer et pousser, le message de commit, les fichiers indexés et l'historique.](images/git-panneau.webp)

Sur l'image : **1** la branche, avec ce que tu as en avance et en retard ; **2** récupérer, tirer, pousser ; **3** le message et le bouton **Valider** ; **4** les fichiers indexés et non indexés ; **5** l'historique.

![Le panneau Git, en détail d'un commit : l'auteur, le message, la liste des fichiers changés et les différences ligne par ligne.](images/git.webp)

Sur l'image : **1** le bouton **Retour** vers la liste ; **2** l'auteur, la date et l'identifiant ; **3** le message du commit ; **4** les fichiers changés ; **5** la différence du fichier choisi, ligne retirée en rouge et ligne ajoutée en vert.

Le bouton **Git** de la colonne de gauche ouvre le contrôle de version du workspace. Ce que tu vois vient de vraies commandes `git` : le panneau n'invente rien. Si Git n'est pas installé, ou si le dossier n'est pas un dépôt, le panneau te le dit avec le message de Git, et propose **Créer un dépôt ici (git init)**.

### La branche et le distant

En haut, tu vois ta **branche** et son écart avec le dépôt distant. Les boutons **Récupérer**, **Tirer** et **Pousser** envoient et reçoivent les changements. Pour une branche qui n'a pas encore de distant, le bouton s'appelle **Publier**. Une commande longue peut s'annuler. Une action qui fait perdre du travail demande d'abord ta confirmation.

### Valider tes changements

1. **Coche** les fichiers à indexer.
2. Écris le **message** du commit dans le champ.
3. Clique sur **Valider**.

Un clic sur un fichier montre ses différences, ligne par ligne : les lignes retirées en rouge, les lignes ajoutées en vert.

### L'historique et les branches

Plus bas, des sections que tu replies à ta guise montrent :

- l'**historique** en graphe ; un clic sur un commit montre son auteur, son message et ses fichiers ;
- les **branches** locales et distantes ;
- les **remisages** (stash), pour mettre tes changements de côté ;
- les **conflits** à résoudre, quand une fusion ou un tirage se heurte à tes changements ;
- les **demandes de fusion GitHub** (pull requests), après connexion à ton compte.

### Ton nom pour les commits

Git signe chaque commit avec un nom et une adresse. Dans **Réglages > Git**, tu les écris une fois pour toutes. Voir [Réglages et raccourcis](@/manuel/reglages-et-raccourcis).

## Le menu Git

Le menu **Git** de la barre de menus lance des commandes de Git **dans le terminal** et en montre le résultat : **Status**, **Init**, **Push**, **Pull**, **Fetch**, **Sync (pull + push)**, **Stage All**, **Branches**, **Stash**, **Apply Stash**, **History**, **Diff** et **Blame** (pour le fichier actif). L'entrée **Commit** ouvre le panneau Git.

> [!attention] Problème connu
> Les entrées du menu Git ont des noms anglais, même quand NKCode est en français, et l'entrée **Pull Request** est grisée avec la mention « À venir ». Les demandes de fusion GitHub se gèrent dans le panneau Git.

## Pour les commandes que le panneau n'offre pas

Utilise le terminal. Le panneau et le terminal travaillent sur le même dépôt : ce que tu fais dans l'un se voit dans l'autre.
