---
titre: NKLogger : écrire le journal de ton programme
resume: Écrire des messages classés par gravité, les envoyer vers la console ou vers des fichiers, choisir la forme des lignes, et écrire sans ralentir ton programme.
ordre: 60
versions: dev
cles: journal log logger sink console fichier rotation niveau motif pattern asynchrone registre trace debug info warn error
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

Un journal (un « log ») est la trace écrite de ce que fait ton programme : il démarre, il charge un fichier, une erreur arrive. Quand un utilisateur te dit « ça ne marche pas », le journal te dit pourquoi.

NKLogger sépare trois choses.

- **Le logger** ([[NkLogger]]) reçoit les messages. Chaque message a un niveau de gravité : `Trace`, `Debug`, `Info`, `Warn`, `Error`, `Critical`, `Fatal`.
- **Les sinks** (les destinations) écrivent le message quelque part : [[NkConsoleSink]] vers la console, [[NkFileSink]] vers un fichier, [[NkRotatingFileSink]] vers des fichiers qui tournent, [[NkDailyFileSink]] vers un fichier par jour. Un logger peut avoir plusieurs sinks.
- **Le motif** (le « pattern ») décrit la forme d'une ligne : la date, le niveau, le nom, le message.

## Quand l'utiliser

- Tu veux voir ce que fait ton programme pendant que tu le développes : [[NkConsoleSink]].
- Tu veux garder une trace pour plus tard, ou pour un utilisateur : [[NkFileSink]].
- Ton journal grossit sans fin : [[NkRotatingFileSink]] garde une taille limite.
- Tu écris beaucoup de messages et tu ne veux pas ralentir le programme : [[NkAsyncLogger]].
- Tu veux un seul logger pour tout le programme : [[NkLog]] et la macro `logger`.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKLogger"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

```cpp fragment
#include "NKLogger/NkLogger.h"                    // NkLogger
#include "NKLogger/NkLogLevel.h"                  // NkLogLevel
#include "NKLogger/Sinks/NkConsoleSink.h"         // NkConsoleSink
#include "NKLogger/Sinks/NkFileSink.h"            // NkFileSink
#include "NKLogger/Sinks/NkRotatingFileSink.h"    // NkRotatingFileSink
#include "NKLogger/Sinks/NkAsyncSink.h"           // NkAsyncLogger
#include "NKLogger/NkLog.h"                       // NkLog et la macro logger

using namespace nkentseu;   // tous les noms de NKLogger vivent dans nkentseu
```

## Ton premier journal

Un [[NkLogger]] a un nom. Tu lui ajoutes un sink avec `AddSink`. Les sinks se passent sous la forme d'un pointeur partagé, que tu crées avec `memory::NkMakeShared`. Ici, la console, sans couleur, avec les erreurs aussi sur la sortie normale.

{{extrait:System/NKLogger/premier_journal#creer}}

Ensuite, une fonction par niveau. `SetLevel` choisit le niveau le plus bas qui passe.

{{extrait:System/NKLogger/premier_journal#ecrire}}

Dans un message, `{0}`, `{1}`... sont remplacés par les arguments, dans l'ordre.

{{extrait:System/NKLogger/premier_journal#arguments}}

Avec un seuil, les messages moins graves sont ignorés. `ShouldLog(niveau)` dit si un niveau passe. Le seuil `NK_OFF` coupe tout.

{{extrait:System/NKLogger/premier_journal#seuil}}

> [!attention] Les accents sont retirés
> Le logger remplace les lettres accentuées par la lettre sans accent : « démarre » s'écrit « demarre » dans le journal. C'est voulu : un fichier de journal se lit partout, sans souci d'encodage. Écris tes messages en sachant cela.

> [!attention] Règle le motif sur le logger, après AddSink
> `AddSink` donne au sink le motif du logger. Un `SetPattern` fait sur le sink avant `AddSink` est remplacé. Écris `journal.SetPattern(...)` après `journal.AddSink(...)`.

{{exemple:System/NKLogger/premier_journal}}

## Les niveaux et les motifs

Il y a sept niveaux, du plus bavard au plus grave : `NK_TRACE`, `NK_DEBUG`, `NK_INFO`, `NK_WARN`, `NK_ERROR`, `NK_CRITICAL`, `NK_FATAL`, plus `NK_OFF` qui coupe tout. `NkLogLevelToString` et `NkLogLevelToShortString` donnent leur nom, `NkStringToLogLevel` lit un nom.

Un motif est un texte où chaque `%` suivi d'une lettre est remplacé par une information.

| Lettre | Sens |
|---|---|
| `%v` | le message |
| `%L` | le niveau en trois lettres (`INF`) |
| `%l` | le niveau en toutes lettres (`info`) |
| `%n` | le nom du logger |
| `%Y` `%m` `%d` | l'année, le mois, le jour |
| `%H` `%M` `%S` | l'heure, la minute, la seconde |
| `%e` | les millisecondes |
| `%t` | le numéro du fil |
| `%s` `%#` `%F` | le fichier source, la ligne, la fonction |
| `%^` `%$` | début et fin de la zone en couleur |
| `%%` | un signe `%` |

Un [[NkLoggerFormatter]] applique un motif à un [[NkLogMessage]]. Tu n'en as pas besoin pour écrire un journal, mais il montre bien l'effet d'un motif.

{{extrait:System/NKLogger/motifs#motif}}

{{extrait:System/NKLogger/motifs#changer}}

{{extrait:System/NKLogger/motifs#niveaux}}

Des motifs tout faits existent : `NkLoggerFormatter::NK_DEFAULT_PATTERN`, `NK_SIMPLE_PATTERN` (le message seul), `NK_DETAILED_PATTERN`, `NK_SHORT_PATTERN`, `NK_ISO8601_PATTERN`, `NK_JSON_PATTERN` et d'autres.

> [!attention] Problème connu : la lettre %f
> Dans le code, `%f` donne les microsecondes et `%F` donne le nom de la fonction. Un commentaire de l'en-tête dit le contraire, et `NK_JSON_PATTERN` emploie `%f` pour la fonction. Pour la fonction, écris `%F`.

{{exemple:System/NKLogger/motifs}}

## Écrire dans un fichier

Un [[NkFileSink]] écrit dans le fichier dont tu donnes le chemin. Avec `true` en second paramètre, il efface l'ancien contenu au départ ; sinon, il ajoute à la suite. `Flush()` force l'écriture sur le disque. `GetFileSize()` donne la taille.

{{extrait:System/NKLogger/fichiers#fichier}}

Un [[NkRotatingFileSink]] change de fichier quand le fichier devient trop gros. Tu donnes la taille maximale et le nombre d'anciens fichiers à garder. Les anciens s'appellent `.0` (le plus récent), `.1`, et ainsi de suite, jusqu'au nombre demandé : avec 2, il n'y a jamais de `.2`.

{{extrait:System/NKLogger/fichiers#tournant}}

Un [[NkDailyFileSink]] change de fichier chaque jour, à l'heure que tu donnes (`NkDailyFileSink(chemin, heure, minute, joursGardés)`).

> [!attention] Problème connu : la limite n'est pas exacte
> La taille est lue sur le disque, et un message écrit n'y est pas toujours déjà compté. Le fichier courant peut donc dépasser la limite avant la rotation. Ne compte pas sur la taille maximale à l'octet près.

{{exemple:System/NKLogger/fichiers}}

## Le logger global et le registre

Pour ne pas passer un logger partout, [[NkLog]] est un logger unique pour tout le programme. La macro `logger` l'atteint et ajoute le fichier, la ligne et la fonction du message.

{{extrait:System/NKLogger/global_et_registre#global}}

`Named(nom)`, `Level(niveau)` et `Pattern(motif)` règlent le logger global et rendent le logger, pour que tu puisses enchaîner l'appel suivant.

{{extrait:System/NKLogger/global_et_registre#chaine}}

> [!attention] Problème connu : Named ne dure pas un seul message
> L'en-tête dit que le nom changé par `Named` ne vaut que pour le message qui suit. En réalité, le nom reste jusqu'au prochain `Named`. Dis le nom que tu veux à chaque fois, comme dans l'exemple.

> [!attention] Le logger global a déjà des destinations
> Au départ, [[NkLog]] écrit dans la console et dans deux fichiers du dossier `logs/` (`app.log`, et un fichier par exécution, les 20 derniers sont gardés). En Debug, la console montre les messages à partir de `Debug`. En Release, elle ne montre que `Error` et plus grave, sur la sortie d'erreur. Pour choisir toi-même, appelle `ClearSinks()` puis `AddSink(...)`, comme dans l'exemple. Les variables d'environnement `NK_LOG_LEVEL` (le seuil), `NK_LOG_CONSOLE` (la console) et `NK_LOG_QUIET` (couper les deux lignes de démarrage) règlent ces valeurs sans recompiler.

> [!attention] Inclure NkRegistry.h avant NkLog.h
> La macro `logger` remplace tous les mots « logger » écrits après `NkLog.h`, même dans les en-têtes que tu inclus ensuite. Si tu utilises le registre, inclus `NkRegistry.h` avant `NkLog.h`. Ne nomme pas non plus une de tes variables `logger`.

Le [[NkRegistry]] garde des loggers par leur nom, pour les retrouver de n'importe où. `GetOrCreate(nom)` rend celui qui existe ou en crée un. `Exists`, `Get`, `Register`, `Unregister`, `SetGlobalLevel` et `FlushAll` servent à les gérer.

{{extrait:System/NKLogger/global_et_registre#registre}}

{{exemple:System/NKLogger/global_et_registre}}

## Écrire sans ralentir : NkAsyncLogger

Écrire dans un fichier prend du temps. Un [[NkAsyncLogger]] met les messages dans une file et les écrit dans un fil de travail, pendant que ton programme continue. `Start()` démarre le fil, `Flush()` attend que la file soit vide, `Stop()` l'arrête.

{{extrait:System/NKLogger/asynchrone#asynchrone}}

Si la file est pleine, une règle dit quoi faire (`SetOverflowPolicy`) : `NK_DROP_OLDEST` jette le plus ancien message, `NK_DROP_NEWEST` jette le nouveau, `NK_BLOCK` fait attendre ton programme.

Deux autres sinks sont utiles. Un [[NkDistributingSink]] envoie chaque message à plusieurs sinks. Un [[NkNullSink]] ne garde rien : pratique pour couper un journal.

{{extrait:System/NKLogger/asynchrone#distribuer}}

> [!attention] Arrête le logger asynchrone avant la fin
> Appelle `Flush()` puis `Stop()` avant de quitter. Sinon, des messages encore dans la file peuvent se perdre.

{{exemple:System/NKLogger/asynchrone}}

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKLogger](@/apprendre/nklogger-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKLogger](@/guides/exemples-nklogger).
- La [référence de NKLogger](@/reference/system/nklogger) liste chaque type et chaque fonction, avec sa signature.
