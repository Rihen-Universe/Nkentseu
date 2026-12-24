---
titre: NKConverse : parler à un modèle de langage
resume: Envoyer une requête à un modèle et recevoir une réponse ou un refus nommé, tenir une conversation, en tirer une spécification, et brancher les fournisseurs, les serveurs locaux, les outils MCP et le service de nos modèles.
ordre: 90
versions: dev
cles: ia ai modèle llm conversation chat dorsal backend requête réponse ollama claude fournisseur json sha256 empreinte mcp oauth magasin service
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

NKConverse est la couche par laquelle nos applications parlent à un modèle de langage. Il répond à trois questions.

- **Comment envoyer une demande et lire la réponse ?** Une [[NkConverseRequest]] part vers un dorsal ([[NkIConverseBackend]]), qui remplit une [[NkConverseReply]] : un texte, ou un refus avec sa raison. Jamais une réponse vide prise pour bonne.
- **Comment tenir un échange ?** [[NkConverseConversation]] garde les tours (l'humain, puis le modèle) et bâtit l'invite. [[NkSpecification]] en tire des exigences, écrites dans un petit fichier texte.
- **Avec quel modèle ?** Le dorsal se remplace sans toucher au reste : un fichier, un programme, un service Ollama, le CLI officiel de Claude, ou une réponse en conserve pour les bancs.

Autour, le module apporte ce dont ces échanges ont besoin : un document JSON ([[NkJsonDoc]]), l'empreinte SHA-256 ([[NkSha256Flux]]), les fournisseurs de modèles avec leurs clés, le client MCP, l'échange OAuth, le magasin de modèles et le service de nos propres modèles.

## Quand l'utiliser

- Tu veux demander quelque chose à un modèle depuis une application : un dorsal et une requête.
- Tu veux un échange à plusieurs tours : [[NkConverseConversation]].
- Tu veux tester ta chaîne sans réseau ni modèle : [[NkConverseBackendConserve]].
- Tu dois lire ou écrire le JSON d'une API de modèle : [[NkJsonDoc]].
- Tu veux savoir si un fichier de modèle est bien celui que tu attends : l'empreinte SHA-256.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKConverse"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

```cpp fragment
#include "NKConverse/NkConverse.h"           // requête, réponse, dorsaux fichier, processus et conserve
#include "NKConverse/NkConverseChat.h"       // conversation et spécification
#include "NKConverse/NkConverseJson.h"       // NkJsonDoc
#include "NKConverse/NkConverseEmpreinte.h"  // SHA-256
#include "NKConverse/NkConverseOllama.h"     // le dorsal Ollama (il tire NKNetwork)
```

Tout vit dans l'espace de noms `nkentseu::converse`.

## Une requête, une réponse

Un dorsal est une classe qui reçoit une requête et remplit une réponse. Tu peux écrire le tien : trois fonctions suffisent.

{{extrait:System/NKConverse/conversation#dorsal}}

La requête porte l'invite (`prompt`) et la demande. La réponse dit si l'appel a réussi (`success`) et, sinon, pourquoi (`error`). `DerniereInvite()` rend les octets vraiment envoyés au dernier appel : c'est ce texte qu'un banc garde, jamais une invite reconstituée de son côté.

{{extrait:System/NKConverse/conversation#requete}}

Les dorsaux fournis :

- **fichier** (`NkConverseBackendFichier`) écrit l'invite dans un fichier et lit la réponse dans un autre. Il marche sans réseau, avec n'importe quel modèle, et sert à rejouer une réponse à l'identique pour comprendre un refus.
- **processus** (`NkConverseBackendProcessus`) lance un programme, lui passe l'invite et lit ce qu'il répond.
- **conserve** ([[NkConverseBackendConserve]]) rend le texte qu'on lui a posé. C'est un instrument de mesure : il fait tourner toute la chaîne sans modèle.
- **Ollama** (`NkConverseOllama.h`) parle à un service HTTP local qui tient le modèle. C'est le seul dorsal qui dépend de NKNetwork.
- **Claude** (`NkConverseClaude.h`) passe par le CLI officiel Claude Code, installé sur la machine.

## Tenir une conversation

[[NkConverseConversation]] garde les tours dans l'ordre. `Envoyer` ajoute ton tour, bâtit l'invite avec tout l'échange, appelle le dorsal et ajoute sa réponse.

{{extrait:System/NKConverse/conversation#conversation}}

Quand le dorsal ne rend rien, `Envoyer` rend `false` et nomme l'erreur. Ton tour reste dans la conversation : il a bien été dit.

{{extrait:System/NKConverse/conversation#refus}}

## Tirer une spécification

[[NkSpecification]] garde chaque phrase de l'humain comme une exigence, et l'échange entier pour savoir d'où elle vient. `Affiner` demande au dorsal de reformuler l'échange en lignes d'exigences ; une réponse sans aucune ligne lisible est refusée, avec sa raison.

{{extrait:System/NKConverse/conversation#specification}}

La spécification s'écrit dans un format texte simple, « nkuispec 1 » : une ligne d'en-tête, puis des lignes « clé = valeur ». `Lire` refuse un texte qui ne commence pas par cet en-tête.

{{extrait:System/NKConverse/conversation#fichier}}

{{exemple:System/NKConverse/conversation}}

## Lire et écrire du JSON

Les API des modèles parlent JSON. [[NkJsonDoc]] range les nœuds dans un pool et les désigne par leur indice. Un indice négatif veut dire « absent », et toutes les lectures l'acceptent : tu donnes une valeur par défaut au lieu de tester chaque étape.

{{extrait:System/NKConverse/json#lire}}

`Chemin` suit des clés et des positions séparées par des points, par exemple `messages.0.role`.

{{extrait:System/NKConverse/json#parcourir}}

Un nœud neuf naît hors de l'arbre ; `Poser` (dans un objet) et `Ajouter` (au bout d'un tableau) le rattachent. `Ecrire` rend le JSON compact.

{{extrait:System/NKConverse/json#modifier}}

{{extrait:System/NKConverse/json#erreur}}

## L'empreinte d'un fichier ou d'un texte

`NkSha256Texte` rend l'empreinte SHA-256 d'un texte en 64 chiffres hexadécimaux. `NkSha256Fichier` lit un fichier par morceaux d'un mégaoctet et rend aussi sa taille. Pour un contenu qui arrive par morceaux, [[NkSha256Flux]] : le découpage ne change pas l'empreinte.

{{extrait:System/NKConverse/empreinte#texte}}

{{extrait:System/NKConverse/empreinte#morceaux}}

## Les fournisseurs, le réseau et le service

Ces parties demandent un réseau ou un programme installé ; les exemples de cette page ne les appellent pas.

- **Les fournisseurs** (`NkConverseFournisseurs.h`) : les réglages de chaque fournisseur de modèles, ses clés et leur coffre, la liste de ses modèles, un test, et la conversation en flux avec des outils.
- **Le transport** (`NkConverseTransport.h`) : HTTP par NKNetwork, ou par `curl` quand HTTPS n'est pas compilé, en flux ou non.
- **La conversation en flux** (`NkConverseChatFlux.h`) et **la tâche sur un autre fil** (`NkConverseChatAsync.h`) : une génération qui ne gèle pas la fenêtre.
- **Les serveurs de la machine** (`NkConverseLocaux.h`) : chercher Ollama, LM Studio, llama.cpp ou vLLM, seulement sur un geste de l'utilisateur.
- **Les outils officiels en ligne de commande** (`NkConverseOutilsCli.h`, `NkConverseAnt.h`) : lancés après l'accord de l'utilisateur.
- **OAuth** (`NkConverseOAuth.h`, `NkConverseOAuthStandard.h`, `NkConverseRetourLocal.h`) : échanger un code d'autorisation contre une clé, avec l'écoute locale du retour sur 127.0.0.1.
- **Le client MCP** (`NkConverseMcp.h`) : brancher un serveur MCP, lister et appeler ses outils, lire ses ressources.
- **Le magasin de modèles** (`NkConverseMagasin.h`) : les dossiers, les manifestes et le modèle par défaut que toutes nos applications connaissent.
- **Le service de nos modèles** (`NkConverseService.h`) : « NKIa servir », au protocole d'Ollama, avec des moteurs remplaçables.
- **Le faux serveur** (`NkConverseFauxServeur.h`) : un serveur local qui parle Ollama, OpenAI et Anthropic, pour les bancs.

## Pour aller plus loin

- Tous les exemples complets sont dans [Les exemples de NKConverse](@/guides/exemples-nkconverse).
- La [référence de NKConverse](@/reference/system/nkconverse) liste chaque type et chaque fonction, avec sa signature.
