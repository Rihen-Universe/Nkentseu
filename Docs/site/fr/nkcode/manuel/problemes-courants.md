---
titre: Problèmes courants et leurs solutions
resume: Les boutons de construction éteints, la construction qui échoue, pas de compilateur, Git absent, une mise à jour impossible, un assistant IA muet, et comment signaler un problème.
ordre: 95
cles: problème erreur panne solution boutons éteints construction échoue compilateur git réseau hors ligne mise à jour ia clé menu grisé signaler capture
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Cherche ton cas dans la liste, puis suis les étapes.

## Les boutons Construire et Démarrer sont éteints

![Les quatre questions à se poser quand les boutons Construire et Démarrer sont éteints.](images/problemes-flux.webp)

Réponds aux étapes dans l'ordre. Les actions détaillées sont dans la liste qui suit.

NKCode construit des **workspaces Jenga**. Sans fichier `.jenga` dans le dossier ouvert, il n'y a rien à construire : le dossier s'ouvre en édition simple, et les boutons restent éteints.

- Ouvre le dossier qui contient le fichier `.jenga` : **Fichier > Ouvrir un workspace (.jenga)…**.
- Ou crée un workspace : **Accueil > Nouveau workspace Jenga…**.
- Si tu viens d'ajouter un `.jenga` dans le dossier ouvert, attends un instant : NKCode le détecte et allume les boutons tout seul.

Voir [Ouvrir ou créer un projet](@/manuel/ouvrir-un-projet).

## La liste des projets est vide

Jenga lit ton fichier `.jenga` pour trouver les projets. Si Jenga ne peut pas le lire, la liste reste vide. Ouvre le fichier et cherche l'erreur dans le panneau **Sortie**. Si le fichier est bon, mets Jenga à jour : **Aide > Mettre à jour > Mettre a jour Jenga**.

## La construction échoue

1. Ouvre le panneau **Problèmes** et lis la **première** erreur.
2. Essaie **Reconstruire tout**.
3. Vérifie la pilule de cible : le bon projet, la bonne plateforme, la bonne configuration.
4. Mets Jenga à jour si l'erreur ne dit rien de clair.

Voir [Construire, lancer et déboguer](@/manuel/construire-et-lancer).

## Aucun compilateur n'est trouvé

Ouvre **Accueil > Toolchains** : tu y vois les compilateurs que Jenga a détectés. S'il n'y en a aucun, installe un compilateur, ou réinstalle NKCode avec l'installeur **complet**, qui en apporte un. Voir [Installer NKCode](@/manuel/installer).

## Windows ou l'antivirus bloque NKCode

NKCode n'est pas encore signé : Windows affiche « éditeur inconnu » et certains antivirus donnent une fausse alerte. Les étapes sont dans [Installer NKCode](@/manuel/installer).

## Git ne répond pas, ou le panneau Git est vide

- Le panneau dit « git manque » : installe Git sur ta machine, puis rouvre NKCode.
- Le panneau dit que le dossier n'est pas un dépôt : clique sur **Créer un dépôt ici (git init)**, ou ouvre le bon dossier.
- Pousser ou tirer échoue : lis le message de Git que le panneau affiche. Il vient de Git lui-même.

Voir [Le terminal et Git](@/manuel/terminal-et-git).

## Je n'ai pas de réseau

Écrire, construire et lancer marchent sans réseau. Seuls le **catalogue** des extensions, la mise à jour **en ligne**, le clonage d'un dépôt et les assistants IA distants en ont besoin. Pour mettre à jour sans réseau, utilise **Mettre à jour depuis un dossier ou un zip…**. Voir [Mettre à jour](@/manuel/mettre-a-jour).

## La mise à jour ne s'installe pas

- NKCode est dans un dossier protégé : il ouvre la page de la publication. Télécharge la version et installe-la toi-même.
- L'archive est refusée : sa taille ou son empreinte ne correspond pas. Télécharge-la de nouveau.
- Rien ne marche : utilise **Revenir à la version précédente**, si l'entrée existe.

## L'assistant IA ne répond pas

1. Regarde la **famille d'IA** choisie, en haut du panneau.
2. Pour un assistant distant, vérifie ta clé ou ton compte dans **Réglages > Comptes**.
3. Pour **Ollama**, vérifie qu'Ollama est installé et lancé. Pour **Codex**, la liste te dit ce qu'il faut configurer.
4. Essaie **NkAI**, qui tourne sur ta machine.

Voir [Les extensions et l'assistant IA](@/manuel/extensions-et-ia).

## Une entrée de menu est grisée

Passe la souris dessus : NKCode dit pourquoi, par exemple « Aucun point d'arrêt posé » ou « Rien ne tourne ».

## Je ne vois pas les menus

Clique sur l'icône à trois traits, en haut à gauche. Pour les garder visibles, coche **Menus toujours visibles** dans **Réglages > Thème**.

## Le texte est trop petit ou trop grand

**Ctrl+molette** change la taille de la zone sous la souris : l'éditeur, le terminal ou l'explorateur, chacun la sienne. **Ctrl+0** remet le zoom à zéro. La taille générale du texte est dans **Réglages > Général**.

## Des erreurs étranges quand j'ouvre un dossier qui contient mon workspace

Si tu ouvres un dossier qui **contient** ton workspace sans en être un, NKCode suit les réglages du workspace le plus proche. Si tu vois encore de fausses erreurs d'inclusion, ouvre directement le dossier du workspace. Voir [L'Explorateur, le défilement épinglé et le dossier conteneur](@/manuel/explorateur-epingle-conteneur).

## Les problèmes connus

Ces défauts sont connus. Ils ne t'empêchent pas de travailler.

- L'entrée de mise à jour de Jenga s'écrit « Mettre a jour Jenga », sans accent.
- Les entrées du menu **Git** ont des noms anglais, et **Pull Request** y est grisée.
- Dans la liste des familles d'IA, « API Anthropic (clé) » peut s'afficher avec un caractère mal codé.

## Signaler un problème

**Aide > Signaler un problème** ouvre la page où tu écris ton rapport. Aide-nous à le comprendre :

1. Dis ce que tu voulais faire, et ce qui est arrivé.
2. Donne la version de NKCode : **Aide > À propos de NKCode**.
3. Joins une image : le bouton **Capture**, dans la barre d'état, photographie la fenêtre de NKCode.
4. Si c'est possible, copie le message d'erreur du panneau **Sortie** ou **Problèmes**.
