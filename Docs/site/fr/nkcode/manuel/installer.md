---
titre: Installer NKCode et le lancer
resume: Où télécharger NKCode, comment l'installer sans droits d'administrateur, quoi faire si Windows ou ton antivirus proteste, et ce que tu vois au premier lancement.
ordre: 10
cles: installer installation télécharger setup exe windows smartscreen antivirus defender version premier lancement jenga compilateur
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Ce que tu installes

NKCode est un éditeur de code. Il sert à écrire, construire et lancer des programmes. Il tourne sur ta machine et ne demande aucun compte pour écrire du code : tout marche hors ligne.

NKCode apporte son propre **Jenga**, l'outil qui construit les projets de la famille Nkentseu. Tu n'as pas besoin d'installer Jenga à part, ni Python.

## Télécharger

Les versions de NKCode sont publiées sur la page des publications : `github.com/Rihen-Universe/NKCode-Beta/releases`. Tu peux aussi l'ouvrir depuis NKCode, avec le menu **Aide > Notes de version**.

Chaque publication contient les fichiers suivants :

| Fichier | Pour qui |
|---|---|
| `NKCode-win64.zip` | Windows 64 bits. Une archive : tu l'extrais, tu lances le programme. |
| `NKCode-linux-x86_64.tar.gz` | Linux 64 bits. |
| un installeur qui se termine par `win64-setup.exe` | Windows, quand la publication en offre un : tu double-cliques. |

> [!note] Deux variantes de l'installeur
> L'installeur **complet** contient aussi un compilateur C et C++. Choisis-le si tu n'as encore aucun compilateur sur ta machine. L'installeur simple utilise ceux que NKCode trouve chez toi.

## Installer

![Le chemin d'une installation en quatre étapes : télécharger, installer, accepter l'avertissement de Windows si besoin, premier lancement.](images/installer-chemin.webp)

Les étapes se lisent de gauche à droite. L'étape **3** n'arrive que si Windows ou ton antivirus proteste.

**Avec l'archive** (Windows) :

1. Extrais `NKCode-win64.zip` dans un dossier où tu peux écrire, par exemple dans ton dossier personnel. Évite `Program Files` : NKCode ne pourrait pas s'y mettre à jour tout seul.
2. Ouvre le dossier `NKCode`, puis double-clique sur `NKCode.exe`.

**Avec l'archive** (Linux) : `tar xzf NKCode-linux-x86_64.tar.gz`, puis lance le programme du dossier `NKCode`.

**Avec l'installeur** : double-clique sur le fichier, suis les écrans, puis lance NKCode depuis le menu Démarrer. L'installation est **par utilisateur** : elle ne demande pas de droits d'administrateur.

## Si Windows ou ton antivirus proteste

NKCode n'est pas encore signé par un éditeur connu de Windows. Deux choses peuvent donc arriver.

- **SmartScreen**, le filtre de Windows, affiche un écran bleu qui parle d'un éditeur inconnu. Clique sur **Informations complémentaires**, puis sur **Exécuter quand même**.
- **Ton antivirus** met l'installeur ou le compilateur embarqué en quarantaine. C'est un faux positif : le nom de la détection finit souvent par `!ml`, ce qui veut dire qu'un modèle statistique a deviné, sans reconnaître un virus connu. Si tu as téléchargé le fichier depuis la page des publications, tu peux le restaurer depuis la quarantaine de ton antivirus.

Télécharge toujours NKCode depuis la page des publications citée plus haut, jamais depuis une autre adresse.

## Le premier lancement

![L'Accueil de NKCode au premier lancement, avec la version et le bouton Guide repérés.](images/installer-accueil.webp)

Sur l'image : **1** la version de NKCode et celle de Jenga ; **2** le bouton **Guide**.

Au démarrage, NKCode ouvre l'**Accueil**. Tu y vois des actions rapides : créer un workspace, ouvrir un dossier, cloner un dépôt Git, ouvrir un exemple. Le chapitre [Ouvrir ou créer un projet](@/manuel/ouvrir-un-projet) les explique une par une.

Pour connaître ta version, ouvre **Aide > À propos de NKCode**. Tu peux aussi lancer `NKCode --version` dans un terminal : NKCode écrit sa version, sans ouvrir de fenêtre.

## Les guides intégrés

NKCode contient des guides interactifs. Ils montrent chaque partie du programme, pas à pas, et reprennent là où tu les as laissés. Ouvre-les avec **Aide > Guides interactifs…**, ou avec le bouton **Guide** de l'Accueil. Un guide te montre les éléments : il ne clique jamais à ta place.

## La suite

- [La fenêtre de NKCode](@/manuel/la-fenetre) : où se trouve chaque chose.
- [Ouvrir ou créer un projet](@/manuel/ouvrir-un-projet).
