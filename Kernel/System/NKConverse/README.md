# NKConverse : parler à un modèle de langage

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref

NKConverse est la couche par laquelle nos applications parlent à un modèle de langage. Une requête
(`NkConverseRequest`) part vers un dorsal (`NkIConverseBackend`), qui remplit une réponse (`NkConverseReply`) : un
texte, ou un refus avec sa raison, jamais une réponse vide prise pour bonne. Le dorsal se remplace sans toucher au
reste : un fichier, un programme, un service Ollama, le CLI officiel de Claude, ou une réponse en conserve pour les
bancs.

Autour : la conversation et la spécification, les fournisseurs de modèles (réglages, clés, coffre, flux avec
outils), le transport HTTP, le client MCP, OAuth, le magasin de modèles, le service de nos propres modèles, un
document JSON et l'empreinte SHA-256. Le module est entièrement en en-têtes ; tout vit dans `nkentseu::converse`.

Le manuel : `Docs/site/fr/nkentseu/manuel/system/nkconverse.md`. Les explications longues de certaines classes :
`Docs/reference/fr/NKConverse/`.

## Ce qu'il contient (`src/NKConverse/`)

| Fichier | Rôle |
| --- | --- |
| `NkConverse.h` | La requête, la réponse, l'interface d'un dorsal, et trois dorsaux : fichier, processus, conserve. |
| `NkConverseChat.h` | La conversation libre (tours, invite, transcription) et la spécification « nkuispec 1 ». |
| `NkConverseChatAsync.h` | Une génération sur un autre fil, qui ne gèle pas la fenêtre : la tâche partagée et sa poignée. |
| `NkConverseChatStream.h` | La conversation en flux avec un fournisseur sur un fil de travail, et la sonde (lister, tester). |
| `NkConverseOllama.h` | Le dorsal Ollama : un service HTTP local qui tient le modèle (le seul dorsal qui dépend de NKNetwork). |
| `NkConverseClaude.h` | Le dorsal Claude par le CLI officiel Claude Code : exécutable, comptes, diagnostic. |
| `NkConverseCliTools.h` | Le pont vers les outils officiels en ligne de commande des fournisseurs, après l'accord de l'utilisateur. |
| `NkConverseAnt.h` | La console d'Anthropic par son outil officiel « ant ». |
| `NkConverseCloudTool.h` | Les grands nuages sans clé, par leur outil officiel déjà connecté (« az », « gcloud ») : un jeton court, demandé à chaque envoi, jamais gardé. |
| `NkConverseProviders.h` | Les fournisseurs : réglages, clés et coffre, liste des modèles, test, conversation en flux avec outils ; un réglage `cloudTool` fait demander le jeton à l'outil du nuage. |
| `NkConverseTransport.h` | Le transport HTTP des fournisseurs : NKNetwork, ou curl quand HTTPS n'est pas compilé. |
| `NkConverseModels.h` | Lister et décrire les modèles (Ollama, CLI Claude), traduire l'effort en budget de réponse. |
| `NkConverseLocalServers.h` | Chercher les serveurs de modèles de la machine (Ollama, LM Studio, llama.cpp, vLLM), sur un geste. |
| `NkConverseMcp.h` | Le client MCP : brancher un serveur, lister et appeler ses outils, lire ses ressources. |
| `NkConverseOAuth.h`, `NkConverseOAuthStandard.h` | L'échange d'un code d'autorisation contre une clé (PKCE, code d'appareil). |
| `NkConverseLocalCallback.h` | L'écoute locale du retour OAuth sur 127.0.0.1. |
| `NkConverseStore.h` | Le magasin de modèles connu de toutes nos applications : dossiers, manifestes, modèle par défaut. |
| `NkConverseService.h` | Le service de nos modèles (« NKIa servir »), au protocole d'Ollama, avec des moteurs remplaçables. |
| `NkConverseJson.h` | `NkJsonDoc`, un document JSON à pool : lire, parcourir, modifier, copier, fusionner, réécrire. |
| `NkConverseFingerprint.h` | L'empreinte SHA-256 d'un texte ou d'un fichier, sans bibliothèque externe. |
| `NkConverseFakeServer.h` | Un faux serveur local qui parle Ollama, OpenAI et Anthropic, pour les bancs. |
| `NkConverse.cpp` | Aucune logique : il inclut quelques en-têtes du module (ChatAsync, Claude, ChatFlux, FauxServeur) et rien d'autre, pour prouver par la construction que chacun tire ce qu'il utilise. |

`tests/` : des suites sans réseau extérieur (`test_converse.cpp`, `test_store.cpp`, `test_service.cpp`, et, depuis le
30/12/2026, `test_cloud_tool.cpp` : de faux « az » et « gcloud » et un faux service sur 127.0.0.1).
`Applications/NKIa/` : la commande de nos modèles (lister, dire où ils sont, servir).

## Dépendances

NKPlatform, NKCore, NKMemory, NKContainers, NKLogger, NKFileSystem, NKThreading, NKTime, NKNetwork (voir
`NKConverse.jenga`).

## Exemple

Trois exemples complets vivent dans `Docs/exemples/System/NKConverse/` (`conversation.cpp`, `json.cpp`,
`empreinte.cpp`), chacun avec sa sortie attendue (`.attendu`). Ils ont été compilés avec les options de
`Docs/exemples/NkDocExemples.jenga`, liés aux bibliothèques de `Build/Lib/Debug-Windows` et exécutés : code 0, sortie
identique à l'attendu. En voici une forme courte de `empreinte.cpp`, compilée, liée et exécutée de même ; elle
affiche les vecteurs de test publiés de SHA-256 :

```cpp
#include "NKConverse/NkConverseFingerprint.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::converse;

int main() {
    NkPrintln("abc : {}", NkSha256Text("abc", 3).CStr());
    NkPrintln("vide : {}", NkSha256Text("", 0).CStr());

    // Le même texte par morceaux : le découpage ne change pas l'empreinte.
    NkSha256Stream flux;
    flux.Start();
    flux.Add("a", 1);
    flux.Add("bc", 2);
    uint8 octets[32];
    flux.Finish(octets);
    NkPrintln("par morceaux, la même : {}", NkSha256Hex(octets) == NkSha256Text("abc", 3));
    return 0;
}
```

Sortie :

```
abc : ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
vide : e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
par morceaux, la même : true
```

## Ce qu'il faut savoir

- Aucun appel réseau ne part sans que l'application le demande : la recherche des serveurs locaux et le lancement des
  outils en ligne de commande attendent un geste ou l'accord de l'utilisateur.
- Les clés des fournisseurs vont au coffre du système (ou dans `cles/<id>.cle`), jamais dans le fichier de réglages.
- `NkConverseBackendCanned` est un instrument de mesure, pas un dorsal de travail : il rend le texte qu'on lui a
  posé, pour éprouver toute la chaîne sans modèle.
