---
titre: NKConverse: talk to a language model
resume: Send a request to a model and get a reply or a named refusal, hold a conversation, turn it into a specification, and plug in providers, local servers, MCP tools and the service of our own models.
ordre: 90
versions: dev
cles: ai model llm conversation chat backend request reply ollama claude provider json sha256 fingerprint mcp oauth store service
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

NKConverse is the layer through which our applications talk to a language model. It answers three questions.

- **How do I send a request and read the reply?** An [[NkConverseRequest]] goes to a backend ([[NkIConverseBackend]]), which fills an [[NkConverseReply]]: a text, or a refusal with its reason. Never an empty reply taken as a good one.
- **How do I hold an exchange?** [[NkConverseConversation]] keeps the turns (the human, then the model) and builds the prompt. [[NkSpecification]] turns them into requirements, written to a small text file.
- **With which model?** The backend can be swapped without touching the rest: a file, a program, an Ollama service, the official Claude CLI, or a canned reply for test benches.

Around this, the module brings what these exchanges need: a JSON document ([[NkJsonDoc]]), the SHA-256 fingerprint ([[NkSha256Flux]]), model providers with their keys, the MCP client, the OAuth exchange, the model store and the service of our own models.

## When to use it

- You want to ask a model something from an application: a backend and a request.
- You want an exchange over several turns: [[NkConverseConversation]].
- You want to test your chain with no network and no model: [[NkConverseBackendConserve]].
- You must read or write the JSON of a model API: [[NkJsonDoc]].
- You want to know whether a model file is the one you expect: the SHA-256 fingerprint.

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKConverse"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKConverse/NkConverse.h"           // request, reply, file, process and canned backends
#include "NKConverse/NkConverseChat.h"       // conversation and specification
#include "NKConverse/NkConverseJson.h"       // NkJsonDoc
#include "NKConverse/NkConverseEmpreinte.h"  // SHA-256
#include "NKConverse/NkConverseOllama.h"     // the Ollama backend (it pulls in NKNetwork)
```

Everything lives in the `nkentseu::converse` namespace.

## One request, one reply

A backend is a class that receives a request and fills a reply. You can write your own: three functions are enough.

{{extrait:System/NKConverse/conversation#dorsal}}

The request carries the prompt and the demand. The reply says whether the call succeeded (`success`) and, if not, why (`error`). `DerniereInvite()` returns the bytes really sent on the last call: a test bench keeps this text, never a prompt rebuilt on its own side.

{{extrait:System/NKConverse/conversation#requete}}

The backends provided:

- **file** (`NkConverseBackendFichier`) writes the prompt to a file and reads the reply from another. It works with no network and any model, and replays a reply exactly, to understand a refusal.
- **process** (`NkConverseBackendProcessus`) runs a program, passes it the prompt and reads what it answers.
- **canned** ([[NkConverseBackendConserve]]) returns the text it was given. It is a measuring instrument: it runs the whole chain with no model.
- **Ollama** (`NkConverseOllama.h`) talks to a local HTTP service that holds the model. It is the only backend that depends on NKNetwork.
- **Claude** (`NkConverseClaude.h`) goes through the official Claude Code CLI, installed on the machine.

## Hold a conversation

[[NkConverseConversation]] keeps the turns in order. `Envoyer` adds your turn, builds the prompt with the whole exchange, calls the backend and adds its reply.

{{extrait:System/NKConverse/conversation#conversation}}

When the backend returns nothing, `Envoyer` returns `false` and names the error. Your turn stays in the conversation: it was said.

{{extrait:System/NKConverse/conversation#refus}}

## Turn it into a specification

[[NkSpecification]] keeps each sentence of the human as a requirement, and the whole exchange to know where it comes from. `Affiner` asks the backend to rephrase the exchange as requirement lines; a reply with no readable line is refused, with its reason.

{{extrait:System/NKConverse/conversation#specification}}

The specification is written in a simple text format, "nkuispec 1": one header line, then "key = value" lines. `Lire` refuses a text that does not start with this header.

{{extrait:System/NKConverse/conversation#fichier}}

{{exemple:System/NKConverse/conversation}}

## Read and write JSON

Model APIs speak JSON. [[NkJsonDoc]] stores the nodes in a pool and names them by their index. A negative index means "missing", and every read accepts it: you give a default value instead of testing each step.

{{extrait:System/NKConverse/json#lire}}

`Chemin` follows keys and positions separated by dots, for example `messages.0.role`.

{{extrait:System/NKConverse/json#parcourir}}

A new node is born outside the tree; `Poser` (in an object) and `Ajouter` (at the end of an array) attach it. `Ecrire` returns compact JSON.

{{extrait:System/NKConverse/json#modifier}}

{{extrait:System/NKConverse/json#erreur}}

## The fingerprint of a file or a text

`NkSha256Texte` returns the SHA-256 fingerprint of a text as 64 hexadecimal digits. `NkSha256Fichier` reads a file in one-megabyte pieces and also returns its size. For content that arrives in pieces, [[NkSha256Flux]]: the split does not change the fingerprint.

{{extrait:System/NKConverse/empreinte#texte}}

{{extrait:System/NKConverse/empreinte#morceaux}}

## Providers, network and service

These parts need a network or an installed program; the examples of this page do not call them.

- **Providers** (`NkConverseFournisseurs.h`): the settings of each model provider, its keys and their vault, the list of its models, a test, and the streamed conversation with tools.
- **Transport** (`NkConverseTransport.h`): HTTP through NKNetwork, or through `curl` when HTTPS is not compiled in, streamed or not.
- **Streamed conversation** (`NkConverseChatFlux.h`) and **the task on another thread** (`NkConverseChatAsync.h`): a generation that does not freeze the window.
- **Servers on this machine** (`NkConverseLocaux.h`): look for Ollama, LM Studio, llama.cpp or vLLM, only on a user gesture.
- **Official command-line tools** (`NkConverseOutilsCli.h`, `NkConverseAnt.h`): launched after the user agrees.
- **OAuth** (`NkConverseOAuth.h`, `NkConverseOAuthStandard.h`, `NkConverseRetourLocal.h`): exchange an authorization code for a key, with the local listener for the callback on 127.0.0.1.
- **The MCP client** (`NkConverseMcp.h`): plug in an MCP server, list and call its tools, read its resources.
- **The model store** (`NkConverseMagasin.h`): the folders, manifests and default model that all our applications know.
- **The service of our models** (`NkConverseService.h`): "NKIa servir", with the Ollama protocol and replaceable engines.
- **The fake server** (`NkConverseFauxServeur.h`): a local server that speaks Ollama, OpenAI and Anthropic, for test benches.

## Going further

- All the complete examples are in [The NKConverse examples](@/guides/exemples-nkconverse).
- The [NKConverse reference](@/reference/system/nkconverse) lists every type and every function, with its signature.
