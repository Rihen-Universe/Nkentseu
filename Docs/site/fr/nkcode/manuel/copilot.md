---
titre: Copilot, en extension
resume: Installer l'extension Copilot et le serveur officiel de GitHub, te connecter toi-même avec un code à usage unique, accepter ou refuser une proposition grisée, désactiver ou retirer l'extension, et savoir ce qui passe sur le réseau.
ordre: 75
cles: copilot github extension proposition grisée complétion tab échap connexion code usage unique npm node serveur langage désactiver retirer réseau mandataire proxy télémétrie
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech -->

## Ce que fait l'extension

L'extension **Copilot (GitHub)** montre dans l'éditeur les propositions de Copilot : un texte grisé apparaît après
ton curseur quand tu fais une pause dans la frappe. **Tab** l'accepte, **Échap** la refuse.

Elle passe par le **serveur de langage officiel de GitHub** (`@github/copilot-language-server`). NKCode ne
l'embarque pas : tu l'installes une fois sur ta machine, et NKCode le lance comme un processus à lui, sans fenêtre.
Tant que l'extension n'est pas installée, ou qu'elle est désactivée, rien ne se lance.

## Installer

1. **Node 22.13 ou plus.** NKCode le cherche dans le `PATH`.
2. **Le serveur de GitHub** (environ 30 Mo). Dans une console :

   ```
   npm install --omit=optional --prefix "<ton profil NKCode>/outils/copilot-language-server" @github/copilot-language-server
   ```

   L'option `--omit=optional` évite les binaires facultatifs (environ 400 Mo) dont NKCode n'a pas besoin. Une
   installation globale (`npm install -g`) est trouvée aussi.
3. **L'extension.** Ouvre la vue **Extensions**, onglet **Installées** : « Copilot (GitHub) » est livrée avec NKCode.
   Installe-la. Sous sa ligne, une bande dit l'état de Copilot. Si le serveur manque, elle le dit et propose
   **Installer le serveur…** : la commande ci-dessus, lancée seulement avec ton accord.

Si Node ou le serveur sont ailleurs, écris-le dans `~/.nkcode/copilot.cfg` :

```
serveur = E:/Outils/copilot-language-server
node    = C:/Programmes/node/node.exe
```

Il te faut aussi **un compte GitHub avec Copilot**. Le plan gratuit « Copilot Free » donne les propositions, dans la
limite de son quota mensuel. L'usage de Copilot relève des conditions d'utilisation de GitHub.

## Te connecter toi-même

1. Dans la bande de l'extension, l'état dit « Copilot : non connecté », avec le message du serveur de GitHub.
2. Clique **Se connecter**. Le serveur de GitHub rend un **code à usage unique** ; la bande l'affiche, avec l'adresse
   `https://github.com/login/device`.
3. Clique **Continuer dans le navigateur**. La page de GitHub s'ouvre : connecte-toi **sur le site de GitHub**, saisis
   le code, accepte. NKCode ne te demande jamais de mot de passe.
4. Reviens dans NKCode : en quelques secondes l'état passe à « Copilot : connecté ».

Tes identifiants sont gardés par le serveur de GitHub lui-même (dans `%LOCALAPPDATA%\github-copilot` sous Windows),
pas par NKCode. **Se déconnecter**, dans la même bande, les oublie.

## Les propositions grisées

- Les propositions ne sont demandées que **quand Copilot est connecté**, et seulement pour l'onglet où tu écris.
- Fais une courte pause dans la frappe : la proposition s'affiche en gris après le curseur.
- **Tab** l'insère. **Échap** la retire. Taper autre chose, déplacer le curseur ou changer d'onglet la retire aussi.

## Désactiver, retirer

- **Désactiver** (dans la bande) : le serveur s'arrête et ne se relance plus ; tes réglages restent. **Activer** le
  rallume.
- **Désinstaller** (dans la vue Extensions) : l'extension quitte ton profil et le serveur s'arrête. Le serveur
  installé par npm reste où tu l'as mis : supprime son dossier si tu n'en veux plus.

## Ce qui passe sur le réseau

- **NKCode lui-même ne parle pas à GitHub.** C'est le serveur de GitHub, lancé par NKCode, qui le fait.
- Au démarrage, **même sans compte**, le serveur de GitHub ouvre une connexion vers GitHub. C'est la sienne.
- Connecté, quand une proposition est demandée, le serveur envoie au service Copilot le texte utile autour de ton
  curseur (le fichier où tu écris, et parfois des extraits d'autres fichiers ouverts), pour calculer la proposition.
- NKCode coupe la télémétrie de Copilot (`telemetry.telemetryLevel = off`).
- NKCode vide pour le serveur les variables `GH_TOKEN`, `GITHUB_TOKEN`, `GH_COPILOT_TOKEN` et
  `GITHUB_COPILOT_TOKEN` : la seule façon d'entrer est la connexion par le navigateur.
- Le serveur respecte le mandataire de ton système (`HTTPS_PROXY`, `HTTP_PROXY`).
- Les bancs de NKCode lancent le serveur **coupé de l'extérieur** : un mandataire fermé sur `127.0.0.1`, et un relevé
  des connexions prouve qu'aucune ne sort de la machine.

## Parler à Copilot dans le panneau IA (le CLI de GitHub)

La conversation avec Copilot passe par l'outil officiel de GitHub, **GitHub Copilot CLI**. NKCode ne le fournit pas
et ne le redistribue pas : tu l'installes toi-même, avec ta propre connexion, par la voie officielle de GitHub.

1. Installe le CLI (une de ces commandes, celles de GitHub) :
   - Windows : `winget install GitHub.Copilot`
   - macOS : `brew install copilot-cli`
   - Linux : `curl -fsSL https://gh.io/copilot-install | bash`
   - partout, avec npm : `npm install -g @github/copilot`

   Il faut un abonnement Copilot actif (et, sous Windows, PowerShell 6 ou plus). La page officielle :
   <https://github.com/github/copilot-cli>.
2. Connecte-toi **toi-même**, dans un terminal : `copilot login`. NKCode ne te connecte jamais et ne lit aucun fichier
   du CLI.
3. Dans NKCode, l'extension Copilot installée, ouvre le panneau IA et choisis **GitHub Copilot (CLI)**, puis écris ta
   question.

Ce que fait NKCode :

- **Il trouve le CLI** dans le `PATH`. Pour un autre chemin, écris dans `~/.nkcode/copilot.cfg` la ligne
  `cli = <chemin du CLI>`. Sous la ligne de Copilot, la vue Extensions dit si le CLI est trouvé ; s'il manque, elle
  montre la commande d'installation de GitHub et le bouton **Page officielle**, rien d'autre.
- **Il lance le CLI en mode ACP** (`copilot --acp`, le mode documenté par GitHub pour les éditeurs) et ouvre une
  session dans le dossier ouvert.
- **Sans connexion, rien n'est envoyé** : le CLI refuse la session, et le fil du panneau te dit de lancer
  `copilot login`. Ta question ne part qu'une fois la session ouverte.
- La réponse arrive **morceau par morceau** dans le fil. Le bouton **Arrêter** l'interrompt.
- **Les outils sont refusés** : NKCode n'offre au CLI ni la lecture de tes fichiers ni son terminal, et refuse chaque
  permission que le CLI demande (modifier un fichier, lancer une commande). Ce que le CLI lit lui-même dans le dossier
  suit ses propres règles : vois la documentation de GitHub.
- Le modèle est celui que tu as choisi dans le CLI.
- **Chaque question compte** dans les requêtes premium de ton abonnement.
- Désactiver l'extension retire **GitHub Copilot (CLI)** du panneau : plus rien ne part.

Ce qui passe sur le réseau : NKCode ne parle pas à GitHub ; c'est le CLI, avec ta connexion, qui le fait. Les bancs
de NKCode lancent le CLI sans compte, avec une configuration jetable (`COPILOT_HOME`) et un mandataire fermé sur
`127.0.0.1` ; le relevé des connexions prouve qu'aucune ne sort de la machine.

## Ce qui n'est pas encore là

L'icône officielle de GitHub sur la ligne de l'extension.

Voir aussi [Les extensions et l'assistant IA](@/manuel/extensions-et-ia).
