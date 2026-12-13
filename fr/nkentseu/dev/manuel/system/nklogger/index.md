# NKLogger : écrire le journal de ton programme

Écrire des messages classés par gravité, les envoyer vers la console ou vers des fichiers, choisir la forme des lignes, et écrire sans ralentir ton programme.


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

```cpp
// Un logger a un nom. Il envoie ses messages à des sinks (des destinations).
NkLogger journal("Application");

// Une destination console, sans couleur, avec les erreurs aussi sur la sortie normale.
auto console = memory::NkMakeShared<NkConsoleSink>();
console->SetColorEnabled(false);
console->SetUseStderrForErrors(false);
journal.AddSink(console);
journal.SetPattern("[%L] %v"); // %L : le niveau en trois lettres, %v : le message
NkPrintln("destinations : {}", journal.GetSinkCount());
```


Ensuite, une fonction par niveau. `SetLevel` choisit le niveau le plus bas qui passe.

```cpp
journal.SetLevel(NkLogLevel::NK_TRACE); // tout laisser passer
journal.Trace("détail très fin");
journal.Debug("pour le développeur");
journal.Info("le programme démarre");
journal.Warn("attention, disque presque plein");
journal.Error("fichier introuvable");
journal.Critical("mémoire épuisée");
```


Dans un message, `{0}`, `{1}`... sont remplacés par les arguments, dans l'ordre.

```cpp
// Les accolades numérotées sont remplacées par les arguments.
journal.Info("{0} fichiers lus en {1} ms", 12, 340);
journal.Info("joueur {0} au niveau {1}", "Rihen", 7);
```


Avec un seuil, les messages moins graves sont ignorés. `ShouldLog(niveau)` dit si un niveau passe. Le seuil `NK_OFF` coupe tout.

```cpp
// Avec un seuil, les messages moins graves sont ignorés.
journal.SetLevel(NkLogLevel::NK_WARN);
journal.Info("ce message est ignoré");
journal.Warn("ce message passe");
NkPrintln("Info passe : {}", journal.ShouldLog(NkLogLevel::NK_INFO) ? "oui" : "non");
NkPrintln("Error passe : {}", journal.ShouldLog(NkLogLevel::NK_ERROR) ? "oui" : "non");
```


> [!attention] Les accents sont retirés
> Le logger remplace les lettres accentuées par la lettre sans accent : « démarre » s'écrit « demarre » dans le journal. C'est voulu : un fichier de journal se lit partout, sans souci d'encodage. Écris tes messages en sachant cela.

> [!attention] Règle le motif sur le logger, après AddSink
> `AddSink` donne au sink le motif du logger. Un `SetPattern` fait sur le sink avant `AddSink` est remplacé. Écris `journal.SetPattern(...)` après `journal.AddSink(...)`.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKLogger) : un logger, une destination console, des niveaux et des arguments.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à premier_journal.attendu.

#include "NKLogger/NkLogger.h"
#include "NKLogger/NkLogLevel.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Un logger a un nom. Il envoie ses messages à des sinks (des destinations).
	NkLogger journal("Application");

	// Une destination console, sans couleur, avec les erreurs aussi sur la sortie normale.
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	console->SetUseStderrForErrors(false);
	journal.AddSink(console);
	journal.SetPattern("[%L] %v"); // %L : le niveau en trois lettres, %v : le message
	NkPrintln("destinations : {}", journal.GetSinkCount());

	journal.SetLevel(NkLogLevel::NK_TRACE); // tout laisser passer
	journal.Trace("détail très fin");
	journal.Debug("pour le développeur");
	journal.Info("le programme démarre");
	journal.Warn("attention, disque presque plein");
	journal.Error("fichier introuvable");
	journal.Critical("mémoire épuisée");

	// Les accolades numérotées sont remplacées par les arguments.
	journal.Info("{0} fichiers lus en {1} ms", 12, 340);
	journal.Info("joueur {0} au niveau {1}", "Rihen", 7);

	// Avec un seuil, les messages moins graves sont ignorés.
	journal.SetLevel(NkLogLevel::NK_WARN);
	journal.Info("ce message est ignoré");
	journal.Warn("ce message passe");
	NkPrintln("Info passe : {}", journal.ShouldLog(NkLogLevel::NK_INFO) ? "oui" : "non");
	NkPrintln("Error passe : {}", journal.ShouldLog(NkLogLevel::NK_ERROR) ? "oui" : "non");
	return 0;
}
```

Sortie :

```text
destinations : 1
[TRC] detail tres fin
[DBG] pour le developpeur
[INF] le programme demarre
[WRN] attention, disque presque plein
[ERR] fichier introuvable
[CRT] memoire epuisee
[INF] 12 fichiers lus en 340 ms
[INF] joueur Rihen au niveau 7
[WRN] ce message passe
Info passe : non
Error passe : oui
```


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

```cpp
// Un NkLogMessage porte un niveau, un texte, et si tu veux le fichier, la ligne, la fonction et le nom du logger.
NkLogMessage message(NkLogLevel::NK_WARN, "disque presque plein", "src/stockage.cpp", 42, "VerifierEspace", "stockage");

// Un motif décrit la forme de la ligne. Chaque lettre après % remplace une information.
NkLoggerFormatter court("[%L] %v");
NkLoggerFormatter nomme("%n | %l | %v");
NkLoggerFormatter source("%s:%# dans %F : %v");
NkPrintln("{}", court.Format(message).CStr());
NkPrintln("{}", nomme.Format(message).CStr());
NkPrintln("{}", source.Format(message).CStr());
```


```cpp
// On peut changer le motif d'un formateur déjà créé, et le relire.
court.SetPattern("<%L> %v");
NkPrintln("{}", court.Format(message).CStr());
NkPrintln("motif courant : {}", court.GetPattern().CStr());
```


```cpp
// Les sept niveaux, du plus bavard au plus grave, et leurs noms.
const NkLogLevel niveaux[7] = {NkLogLevel::NK_TRACE, NkLogLevel::NK_DEBUG, NkLogLevel::NK_INFO, NkLogLevel::NK_WARN,
							   NkLogLevel::NK_ERROR, NkLogLevel::NK_CRITICAL, NkLogLevel::NK_FATAL};
for (nk_int32 i = 0; i < 7; ++i) {
	NkPrintln("  {} : court {}, long {}", i, NkLogLevelToShortString(niveaux[i]), NkLogLevelToString(niveaux[i]));
}
NkPrintln("\"warning\" se lit comme : {}", NkLogLevelToString(NkStringToLogLevel("warning")));
```


Des motifs tout faits existent : `NkLoggerFormatter::NK_DEFAULT_PATTERN`, `NK_SIMPLE_PATTERN` (le message seul), `NK_DETAILED_PATTERN`, `NK_SHORT_PATTERN`, `NK_ISO8601_PATTERN`, `NK_JSON_PATTERN` et d'autres.

> [!attention] Problème connu : la lettre %f
> Dans le code, `%f` donne les microsecondes et `%F` donne le nom de la fonction. Un commentaire de l'en-tête dit le contraire, et `NK_JSON_PATTERN` emploie `%f` pour la fonction. Pour la fonction, écris `%F`.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKLogger) : les motifs (patterns) du formateur et les niveaux de log.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à motifs.attendu.

#include "NKLogger/NkLoggerFormatter.h"
#include "NKLogger/NkLogMessage.h"
#include "NKLogger/NkLogLevel.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Un NkLogMessage porte un niveau, un texte, et si tu veux le fichier, la ligne, la fonction et le nom du logger.
	NkLogMessage message(NkLogLevel::NK_WARN, "disque presque plein", "src/stockage.cpp", 42, "VerifierEspace", "stockage");

	// Un motif décrit la forme de la ligne. Chaque lettre après % remplace une information.
	NkLoggerFormatter court("[%L] %v");
	NkLoggerFormatter nomme("%n | %l | %v");
	NkLoggerFormatter source("%s:%# dans %F : %v");
	NkPrintln("{}", court.Format(message).CStr());
	NkPrintln("{}", nomme.Format(message).CStr());
	NkPrintln("{}", source.Format(message).CStr());

	// On peut changer le motif d'un formateur déjà créé, et le relire.
	court.SetPattern("<%L> %v");
	NkPrintln("{}", court.Format(message).CStr());
	NkPrintln("motif courant : {}", court.GetPattern().CStr());

	// Les sept niveaux, du plus bavard au plus grave, et leurs noms.
	const NkLogLevel niveaux[7] = {NkLogLevel::NK_TRACE, NkLogLevel::NK_DEBUG, NkLogLevel::NK_INFO, NkLogLevel::NK_WARN,
								   NkLogLevel::NK_ERROR, NkLogLevel::NK_CRITICAL, NkLogLevel::NK_FATAL};
	for (nk_int32 i = 0; i < 7; ++i) {
		NkPrintln("  {} : court {}, long {}", i, NkLogLevelToShortString(niveaux[i]), NkLogLevelToString(niveaux[i]));
	}
	NkPrintln("\"warning\" se lit comme : {}", NkLogLevelToString(NkStringToLogLevel("warning")));
	return 0;
}
```

Sortie :

```text
[WRN] disque presque plein
stockage | warning | disque presque plein
stockage.cpp:42 dans VerifierEspace : disque presque plein
<WRN> disque presque plein
motif courant : <%L> %v
  0 : court TRC, long trace
  1 : court DBG, long debug
  2 : court INF, long info
  3 : court WRN, long warning
  4 : court ERR, long error
  5 : court CRT, long critical
  6 : court FTL, long fatal
"warning" se lit comme : warning
```


## Écrire dans un fichier

Un [[NkFileSink]] écrit dans le fichier dont tu donnes le chemin. Avec `true` en second paramètre, il efface l'ancien contenu au départ ; sinon, il ajoute à la suite. `Flush()` force l'écriture sur le disque. `GetFileSize()` donne la taille.

```cpp
// Un NkFileSink écrit dans un fichier. Le second paramètre vrai efface l'ancien contenu au départ.
NkLogger journal("Fichier");
auto sinkFichier = memory::NkMakeShared<NkFileSink>("Build/DocExemples/journal.log", true);
journal.AddSink(sinkFichier);
journal.SetPattern("[%L] %v");
journal.Info("premier message");
journal.Warn("deuxième message");
journal.Error("troisième message");
journal.Flush(); // force l'écriture sur le disque
MontrerFichier("Build/DocExemples/journal.log");
NkPrintln("taille : {} octets", sinkFichier->GetFileSize());
```


Un [[NkRotatingFileSink]] change de fichier quand le fichier devient trop gros. Tu donnes la taille maximale et le nombre d'anciens fichiers à garder. Les anciens s'appellent `.0` (le plus récent), `.1`, et ainsi de suite, jusqu'au nombre demandé : avec 2, il n'y a jamais de `.2`.

```cpp
// Un NkRotatingFileSink change de fichier quand il devient trop gros.
// Ici : 120 octets de limite, et 2 anciens fichiers gardés (.0 est le plus récent, il n'y aura jamais de .2).
::remove("Build/DocExemples/tournant.log");
::remove("Build/DocExemples/tournant.log.0");
::remove("Build/DocExemples/tournant.log.1");
::remove("Build/DocExemples/tournant.log.2");
NkLogger tournant("Tournant");
tournant.AddSink(memory::NkMakeShared<NkRotatingFileSink>("Build/DocExemples/tournant.log", 120, 2));
tournant.SetPattern("%v");
for (nk_int32 i = 1; i <= 22; ++i) {
	tournant.Info("message numero {0} du journal tournant", i);
}
tournant.Flush();
NkPrintln("tournant.log   : {}", Existe("Build/DocExemples/tournant.log") ? "existe" : "absent");
NkPrintln("tournant.log.0 : {}", Existe("Build/DocExemples/tournant.log.0") ? "existe" : "absent");
NkPrintln("tournant.log.1 : {}", Existe("Build/DocExemples/tournant.log.1") ? "existe" : "absent");
NkPrintln("tournant.log.2 : {}", Existe("Build/DocExemples/tournant.log.2") ? "existe" : "absent");
```


Un [[NkDailyFileSink]] change de fichier chaque jour, à l'heure que tu donnes (`NkDailyFileSink(chemin, heure, minute, joursGardés)`).

> [!attention] Problème connu : la limite n'est pas exacte
> La taille est lue sur le disque, et un message écrit n'y est pas toujours déjà compté. Le fichier courant peut donc dépasser la limite avant la rotation. Ne compte pas sur la taille maximale à l'octet près.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKLogger) : écrire le journal dans un fichier, puis dans des fichiers qui tournent.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fichiers.attendu.

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKLogger/Sinks/NkRotatingFileSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"
#include <stdio.h>

using namespace nkentseu;

// Petite aide : affiche les lignes d'un fichier texte, ou dit qu'il n'existe pas.
static void MontrerFichier(const char *chemin) {
	FILE *fichier = ::fopen(chemin, "rb");
	if (fichier == nullptr) {
		NkPrintln("  {} : absent", chemin);
		return;
	}
	NkPrintln("  {} :", chemin);
	char ligne[256];
	while (::fgets(ligne, sizeof(ligne), fichier) != nullptr) {
		for (char *c = ligne; *c != '\0'; ++c) {
			if (*c == '\n' || *c == '\r') {
				*c = '\0'; // retire la fin de ligne
				break;
			}
		}
		NkPrintln("    {}", ligne);
	}
	::fclose(fichier);
}

// Petite aide : dit si un fichier existe.
static bool Existe(const char *chemin) {
	FILE *fichier = ::fopen(chemin, "rb");
	if (fichier == nullptr) {
		return false;
	}
	::fclose(fichier);
	return true;
}

int main() {
	// Un NkFileSink écrit dans un fichier. Le second paramètre vrai efface l'ancien contenu au départ.
	NkLogger journal("Fichier");
	auto sinkFichier = memory::NkMakeShared<NkFileSink>("Build/DocExemples/journal.log", true);
	journal.AddSink(sinkFichier);
	journal.SetPattern("[%L] %v");
	journal.Info("premier message");
	journal.Warn("deuxième message");
	journal.Error("troisième message");
	journal.Flush(); // force l'écriture sur le disque
	MontrerFichier("Build/DocExemples/journal.log");
	NkPrintln("taille : {} octets", sinkFichier->GetFileSize());

	// Un NkRotatingFileSink change de fichier quand il devient trop gros.
	// Ici : 120 octets de limite, et 2 anciens fichiers gardés (.0 est le plus récent, il n'y aura jamais de .2).
	::remove("Build/DocExemples/tournant.log");
	::remove("Build/DocExemples/tournant.log.0");
	::remove("Build/DocExemples/tournant.log.1");
	::remove("Build/DocExemples/tournant.log.2");
	NkLogger tournant("Tournant");
	tournant.AddSink(memory::NkMakeShared<NkRotatingFileSink>("Build/DocExemples/tournant.log", 120, 2));
	tournant.SetPattern("%v");
	for (nk_int32 i = 1; i <= 22; ++i) {
		tournant.Info("message numero {0} du journal tournant", i);
	}
	tournant.Flush();
	NkPrintln("tournant.log   : {}", Existe("Build/DocExemples/tournant.log") ? "existe" : "absent");
	NkPrintln("tournant.log.0 : {}", Existe("Build/DocExemples/tournant.log.0") ? "existe" : "absent");
	NkPrintln("tournant.log.1 : {}", Existe("Build/DocExemples/tournant.log.1") ? "existe" : "absent");
	NkPrintln("tournant.log.2 : {}", Existe("Build/DocExemples/tournant.log.2") ? "existe" : "absent");
	return 0;
}
```

Sortie :

```text
  Build/DocExemples/journal.log :
    [INF] premier message
    [WRN] deuxieme message
    [ERR] troisieme message
taille : 69 octets
tournant.log   : existe
tournant.log.0 : existe
tournant.log.1 : existe
tournant.log.2 : absent
```


## Le logger global et le registre

Pour ne pas passer un logger partout, [[NkLog]] est un logger unique pour tout le programme. La macro `logger` l'atteint et ajoute le fichier, la ligne et la fonction du message.

```cpp
// Le logger global : un seul pour tout le programme. Au départ, il a déjà une console et deux fichiers.
// Ici, on enlève ces destinations et on met la nôtre : la sortie ne dépend plus de la configuration.
auto console = memory::NkMakeShared<NkConsoleSink>();
console->SetColorEnabled(false);
NkLog::Instance().ClearSinks();
NkLog::Instance().AddSink(console);
// Initialize règle son nom, son motif et son seuil. Le motif "%n" donne le nom du logger.
NkLog::Initialize("Jeu", "[%L] %n : %v", NkLogLevel::NK_INFO);
logger.Info("le jeu démarre");
logger.Info("niveau {0} chargé", 3);
logger.Debug("ce détail est ignoré, car le seuil est Info");
```


`Named(nom)`, `Level(niveau)` et `Pattern(motif)` règlent le logger global et rendent le logger, pour que tu puisses enchaîner l'appel suivant.

```cpp
// Named change le nom du logger global, et on peut chaîner l'appel suivant. Ce nom RESTE jusqu'au prochain Named.
logger.Named("Reseau").Info("paquet reçu : {0} octets", 512);
logger.Named("Jeu").Info("retour au nom Jeu");
```


> [!attention] Problème connu : Named ne dure pas un seul message
> L'en-tête dit que le nom changé par `Named` ne vaut que pour le message qui suit. En réalité, le nom reste jusqu'au prochain `Named`. Dis le nom que tu veux à chaque fois, comme dans l'exemple.

> [!attention] Le logger global a déjà des destinations
> Au départ, [[NkLog]] écrit dans la console et dans deux fichiers du dossier `logs/` (`app.log`, et un fichier par exécution, les 20 derniers sont gardés). En Debug, la console montre les messages à partir de `Debug`. En Release, elle ne montre que `Error` et plus grave, sur la sortie d'erreur. Pour choisir toi-même, appelle `ClearSinks()` puis `AddSink(...)`, comme dans l'exemple. Les variables d'environnement `NK_LOG_LEVEL` (le seuil), `NK_LOG_CONSOLE` (la console) et `NK_LOG_QUIET` (couper les deux lignes de démarrage) règlent ces valeurs sans recompiler.

> [!attention] Inclure NkRegistry.h avant NkLog.h
> La macro `logger` remplace tous les mots « logger » écrits après `NkLog.h`, même dans les en-têtes que tu inclus ensuite. Si tu utilises le registre, inclus `NkRegistry.h` avant `NkLog.h`. Ne nomme pas non plus une de tes variables `logger`.

Le [[NkRegistry]] garde des loggers par leur nom, pour les retrouver de n'importe où. `GetOrCreate(nom)` rend celui qui existe ou en crée un. `Exists`, `Get`, `Register`, `Unregister`, `SetGlobalLevel` et `FlushAll` servent à les gérer.

```cpp
// Le registre garde des loggers par leur nom. GetOrCreate rend celui qui existe, ou en crée un.
NkRegistry &registre = NkRegistry::Instance();
NkPrintln("Audio existe : {}", registre.Exists("Audio") ? "oui" : "non");
auto audio = registre.GetOrCreate("Audio");
NkPrintln("Audio existe maintenant : {}", registre.Exists("Audio") ? "oui" : "non");
NkPrintln("même logger à la deuxième demande : {}", registre.GetOrCreate("Audio").Get() == audio.Get() ? "oui" : "non");
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKLogger) : le logger global (la macro logger), puis le registre de loggers nommés.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à global_et_registre.attendu.

#include "NKLogger/NkRegistry.h" // avant NkLog.h : la macro logger de NkLog.h renomme tout mot « logger » qui suit
#include "NKLogger/NkLog.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Le logger global : un seul pour tout le programme. Au départ, il a déjà une console et deux fichiers.
	// Ici, on enlève ces destinations et on met la nôtre : la sortie ne dépend plus de la configuration.
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	NkLog::Instance().ClearSinks();
	NkLog::Instance().AddSink(console);
	// Initialize règle son nom, son motif et son seuil. Le motif "%n" donne le nom du logger.
	NkLog::Initialize("Jeu", "[%L] %n : %v", NkLogLevel::NK_INFO);
	logger.Info("le jeu démarre");
	logger.Info("niveau {0} chargé", 3);
	logger.Debug("ce détail est ignoré, car le seuil est Info");

	// Named change le nom du logger global, et on peut chaîner l'appel suivant. Ce nom RESTE jusqu'au prochain Named.
	logger.Named("Reseau").Info("paquet reçu : {0} octets", 512);
	logger.Named("Jeu").Info("retour au nom Jeu");

	// Le registre garde des loggers par leur nom. GetOrCreate rend celui qui existe, ou en crée un.
	NkRegistry &registre = NkRegistry::Instance();
	NkPrintln("Audio existe : {}", registre.Exists("Audio") ? "oui" : "non");
	auto audio = registre.GetOrCreate("Audio");
	NkPrintln("Audio existe maintenant : {}", registre.Exists("Audio") ? "oui" : "non");
	NkPrintln("même logger à la deuxième demande : {}", registre.GetOrCreate("Audio").Get() == audio.Get() ? "oui" : "non");
	return 0;
}
```

Sortie :

```text
[INF] Jeu : le jeu demarre
[INF] Jeu : niveau 3 charge
[INF] Reseau : paquet recu : 512 octets
[INF] Jeu : retour au nom Jeu
Audio existe : non
Audio existe maintenant : oui
même logger à la deuxième demande : oui
```


## Écrire sans ralentir : NkAsyncLogger

Écrire dans un fichier prend du temps. Un [[NkAsyncLogger]] met les messages dans une file et les écrit dans un fil de travail, pendant que ton programme continue. `Start()` démarre le fil, `Flush()` attend que la file soit vide, `Stop()` l'arrête.

```cpp
// Un NkAsyncLogger met les messages dans une file. Un fil de travail les écrit pendant que ton programme continue.
NkAsyncLogger journal("Asynchrone", 1024, 50);
auto console = memory::NkMakeShared<NkConsoleSink>();
console->SetColorEnabled(false);
journal.AddSink(console);
journal.SetPattern("[%L] %v");
journal.Start();
NkPrintln("fil de travail démarré : {}", journal.IsRunning() ? "oui" : "non");
for (nk_int32 i = 1; i <= 3; ++i) {
	journal.Info("message asynchrone {0}", i);
}
journal.Flush(); // attend que la file soit vidée
journal.Stop();
NkPrintln("fil de travail arrêté : {}", journal.IsRunning() ? "non, il tourne" : "oui");
```


Si la file est pleine, une règle dit quoi faire (`SetOverflowPolicy`) : `NK_DROP_OLDEST` jette le plus ancien message, `NK_DROP_NEWEST` jette le nouveau, `NK_BLOCK` fait attendre ton programme.

Deux autres sinks sont utiles. Un [[NkDistributingSink]] envoie chaque message à plusieurs sinks. Un [[NkNullSink]] ne garde rien : pratique pour couper un journal.

```cpp
// Un NkDistributingSink envoie chaque message à plusieurs destinations, un NkNullSink ne garde rien.
auto vers1 = memory::NkMakeShared<NkNullSink>();
auto vers2 = memory::NkMakeShared<NkNullSink>();
NkDistributingSink distributeur;
distributeur.AddSink(vers1);
distributeur.AddSink(vers2);
NkPrintln("destinations du distributeur : {}", distributeur.GetSinkCount());
NkPrintln("vers1 en fait partie : {}", distributeur.ContainsSink(vers1) ? "oui" : "non");
distributeur.RemoveSink(vers1);
NkPrintln("après retrait : {}", distributeur.GetSinkCount());
```


> [!attention] Arrête le logger asynchrone avant la fin
> Appelle `Flush()` puis `Stop()` avant de quitter. Sinon, des messages encore dans la file peuvent se perdre.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKLogger) : un logger asynchrone, plusieurs destinations et une destination qui jette tout.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à asynchrone.attendu.

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkAsyncSink.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKLogger/Sinks/NkNullSink.h"
#include "NKLogger/Sinks/NkDistributingSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Un NkAsyncLogger met les messages dans une file. Un fil de travail les écrit pendant que ton programme continue.
	NkAsyncLogger journal("Asynchrone", 1024, 50);
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	journal.AddSink(console);
	journal.SetPattern("[%L] %v");
	journal.Start();
	NkPrintln("fil de travail démarré : {}", journal.IsRunning() ? "oui" : "non");
	for (nk_int32 i = 1; i <= 3; ++i) {
		journal.Info("message asynchrone {0}", i);
	}
	journal.Flush(); // attend que la file soit vidée
	journal.Stop();
	NkPrintln("fil de travail arrêté : {}", journal.IsRunning() ? "non, il tourne" : "oui");

	// Un NkDistributingSink envoie chaque message à plusieurs destinations, un NkNullSink ne garde rien.
	auto vers1 = memory::NkMakeShared<NkNullSink>();
	auto vers2 = memory::NkMakeShared<NkNullSink>();
	NkDistributingSink distributeur;
	distributeur.AddSink(vers1);
	distributeur.AddSink(vers2);
	NkPrintln("destinations du distributeur : {}", distributeur.GetSinkCount());
	NkPrintln("vers1 en fait partie : {}", distributeur.ContainsSink(vers1) ? "oui" : "non");
	distributeur.RemoveSink(vers1);
	NkPrintln("après retrait : {}", distributeur.GetSinkCount());
	return 0;
}
```

Sortie :

```text
fil de travail démarré : oui
[INF] message asynchrone 1
[INF] message asynchrone 2
[INF] message asynchrone 3
fil de travail arrêté : oui
destinations du distributeur : 2
vers1 en fait partie : oui
après retrait : 1
```


## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKLogger](@/apprendre/nklogger-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKLogger](@/guides/exemples-nklogger).
- La [référence de NKLogger](@/reference/system/nklogger) liste chaque type et chaque fonction, avec sa signature.
