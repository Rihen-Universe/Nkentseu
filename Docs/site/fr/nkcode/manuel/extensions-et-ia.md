---
titre: Les extensions et l'assistant IA
resume: Installer des thèmes, des extraits de code et des langages, puis te faire aider par l'assistant IA : choisir l'assistant et le mode, poser une question, accepter ou refuser une proposition.
ordre: 70
cles: extensions catalogue nkext thème snippet langage installer désinstaller ia assistant nkai ollama claude codex agent modèle conversation proposition clé compte
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Les extensions

![La vue Extensions de NKCode : la recherche, les onglets Installées et Catalogue, et la liste des extensions installées.](images/extensions.webp)

Sur l'image : **1** le bouton de la vue Extensions ; **2** la recherche ; **3** les onglets **Installées** et **Catalogue** ; **4** une extension, avec son nom, sa version et ce qu'elle apporte ; **5** le bouton **Désinstaller**.

Une extension ajoute quelque chose à NKCode : un thème, des extraits de code, des configurations d'exécution, un langage. Le bouton **Extensions** de la colonne de gauche ouvre leur vue.

### Ce qui est installé

L'onglet **Installées** liste trois sortes d'extensions : celles qui sont **intégrées** à NKCode, celles de **ton profil**, et celles **livrées avec NKCode**, que tu installes sans connexion. Pour chacune, tu peux l'utiliser, l'ouvrir ou la désinstaller.

### Le catalogue en ligne

L'onglet **Catalogue** liste les extensions publiées, par catégorie : thèmes, extraits de code, configurations d'exécution, langages. Sans connexion, il te le dit, et le reste de NKCode continue de marcher.

### Depuis un fichier

**Installer depuis un fichier…** prend un paquet **`.nkext`** : un collègue te l'a envoyé, ou tu l'as écrit toi-même.

### Où trouver le résultat

Les thèmes des extensions apparaissent ensuite dans **Réglages > Thème**, à côté des thèmes de NKCode. Voir [Réglages et raccourcis](@/manuel/reglages-et-raccourcis).

## L'assistant IA

![Le panneau de l'assistant IA avec la liste des modèles ouverte.](images/assistant.webp)

Sur l'image : **1** la famille d'IA ; **2** l'historique et la nouvelle conversation ; **3** la liste des modèles de la famille ; **4** la zone où tu écris ; **5** le modèle choisi ; **6** le mode (par exemple Agent) ; **7** le bouton d'envoi.

L'assistant est un panneau qui s'ouvre à droite de la fenêtre. Ouvre-le avec **Ctrl+Maj+A**, avec le bouton de la petite bande, ou avec le menu **IA > Basculer l'assistant IA**.

### Choisir l'assistant

La liste du haut s'appelle **Famille d'IA**. Elle change d'assistant, chacun avec ses propres réglages. Selon ta machine, tu y trouves :

- **NkAI**, notre assistant, qui tourne **sur ta machine** ;
- **Ollama**, qui fait tourner des modèles **sur ta machine** aussi, si tu l'as installé ;
- **Claude Code**, l'**API Anthropic** et **Codex**, qui sont des services **distants**.

Pour un assistant distant, il faut un compte ou une clé. Ils se règlent dans **Réglages > Comptes**. Les clés vont dans le coffre de ton système, jamais en clair dans un fichier. Un service distant peut être payant : vérifie les conditions de ton abonnement.

> [!attention] Problème connu
> Dans la liste des familles, le nom « API Anthropic (clé) » peut s'afficher avec un caractère mal codé à la place du « é ».

### Poser une question

1. Écris ta demande dans le champ du bas : « Demandez à l'IA… ».
2. Appuie sur **Entrée**, ou clique sur la flèche, pour l'envoyer.

### Le modèle et le mode

- La pastille du **modèle** choisit le modèle de l'assistant qui répond.
- Le **mode** décide de ce que l'IA peut faire. En **Agent**, elle peut agir dans le workspace. Dans l'autre mode, elle répond seulement.

### Les conversations

Le **+** commence une conversation neuve. L'**horloge** rouvre les anciennes.

### Les propositions de code

Quand l'IA propose du code, la proposition s'ouvre dans un **onglet**. Tu l'**acceptes** ou tu la **refuses**.

### Le menu IA

Le menu **IA** donne des raccourcis pour les demandes courantes. Sélectionne du code, puis choisis : **Expliquer la sélection**, **Corriger la sélection**, **Optimiser la sélection**, **Générer des tests**, **Générer la documentation** ou **Revue de code**. **Message de commit (IA)** écrit un message pour tes changements en cours.

La commande **IA : suggestions pendant la frappe (activer / couper)**, dans la palette, allume ou éteint les suggestions qui arrivent pendant que tu écris.

### Garde un œil critique

Une IA se trompe. Relis chaque proposition, construis, lance les tests, puis seulement valide avec Git.
