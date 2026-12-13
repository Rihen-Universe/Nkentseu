# NKLogger: write the log of your program

Write messages sorted by severity, send them to the console or to files, choose the shape of the lines, and write without slowing your program down.


## What it is for

A log is the written trace of what your program does: it starts, it loads a file, an error happens. When a user tells you "it does not work", the log tells you why.

NKLogger separates three things.

- **The logger** ([[NkLogger]]) receives the messages. Each message has a severity level: `Trace`, `Debug`, `Info`, `Warn`, `Error`, `Critical`, `Fatal`.
- **The sinks** (the destinations) write the message somewhere: [[NkConsoleSink]] to the console, [[NkFileSink]] to a file, [[NkRotatingFileSink]] to files that rotate, [[NkDailyFileSink]] to one file per day. A logger can have several sinks.
- **The pattern** describes the shape of a line: the date, the level, the name, the message.

## When to use it

- You want to see what your program does while you develop it: [[NkConsoleSink]].
- You want to keep a trace for later, or for a user: [[NkFileSink]].
- Your log grows without end: [[NkRotatingFileSink]] keeps a size limit.
- You write many messages and you do not want to slow the program down: [[NkAsyncLogger]].
- You want one single logger for the whole program: [[NkLog]] and the `logger` macro.

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKLogger"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKLogger/NkLogger.h"                    // NkLogger
#include "NKLogger/NkLogLevel.h"                  // NkLogLevel
#include "NKLogger/Sinks/NkConsoleSink.h"         // NkConsoleSink
#include "NKLogger/Sinks/NkFileSink.h"            // NkFileSink
#include "NKLogger/Sinks/NkRotatingFileSink.h"    // NkRotatingFileSink
#include "NKLogger/Sinks/NkAsyncSink.h"           // NkAsyncLogger
#include "NKLogger/NkLog.h"                       // NkLog and the logger macro

using namespace nkentseu;   // all the names of NKLogger live in nkentseu
```

## Your first log

A [[NkLogger]] has a name. You add a sink to it with `AddSink`. Sinks are passed as a shared pointer, that you create with `memory::NkMakeShared`. Here, the console, with no color, and with errors also on the normal output.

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


Then, one function per level. `SetLevel` chooses the lowest level that gets through.

```cpp
journal.SetLevel(NkLogLevel::NK_TRACE); // tout laisser passer
journal.Trace("détail très fin");
journal.Debug("pour le développeur");
journal.Info("le programme démarre");
journal.Warn("attention, disque presque plein");
journal.Error("fichier introuvable");
journal.Critical("mémoire épuisée");
```


In a message, `{0}`, `{1}`... are replaced by the arguments, in order.

```cpp
// Les accolades numérotées sont remplacées par les arguments.
journal.Info("{0} fichiers lus en {1} ms", 12, 340);
journal.Info("joueur {0} au niveau {1}", "Rihen", 7);
```


With a threshold, the less serious messages are ignored. `ShouldLog(level)` tells if a level gets through. The `NK_OFF` threshold cuts everything.

```cpp
// Avec un seuil, les messages moins graves sont ignorés.
journal.SetLevel(NkLogLevel::NK_WARN);
journal.Info("ce message est ignoré");
journal.Warn("ce message passe");
NkPrintln("Info passe : {}", journal.ShouldLog(NkLogLevel::NK_INFO) ? "oui" : "non");
NkPrintln("Error passe : {}", journal.ShouldLog(NkLogLevel::NK_ERROR) ? "oui" : "non");
```


> [!attention] Accents are removed
> The logger replaces accented letters by the letter without the accent: "démarre" is written "demarre" in the log. This is on purpose: a log file can be read anywhere, with no encoding problem. Write your messages knowing this.

> [!attention] Set the pattern on the logger, after AddSink
> `AddSink` gives the sink the pattern of the logger. A `SetPattern` done on the sink before `AddSink` is replaced. Write `journal.SetPattern(...)` after `journal.AddSink(...)`.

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


## Levels and patterns

There are seven levels, from the most talkative to the most serious: `NK_TRACE`, `NK_DEBUG`, `NK_INFO`, `NK_WARN`, `NK_ERROR`, `NK_CRITICAL`, `NK_FATAL`, plus `NK_OFF` that cuts everything. `NkLogLevelToString` and `NkLogLevelToShortString` give their name, `NkStringToLogLevel` reads a name.

A pattern is a text where each `%` followed by a letter is replaced by a piece of information.

| Letter | Meaning |
|---|---|
| `%v` | the message |
| `%L` | the level in three letters (`INF`) |
| `%l` | the level in full (`info`) |
| `%n` | the name of the logger |
| `%Y` `%m` `%d` | the year, the month, the day |
| `%H` `%M` `%S` | the hour, the minute, the second |
| `%e` | the milliseconds |
| `%t` | the number of the thread |
| `%s` `%#` `%F` | the source file, the line, the function |
| `%^` `%$` | start and end of the colored zone |
| `%%` | a `%` sign |

A [[NkLoggerFormatter]] applies a pattern to a [[NkLogMessage]]. You do not need one to write a log, but it shows well the effect of a pattern.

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


Ready-made patterns exist: `NkLoggerFormatter::NK_DEFAULT_PATTERN`, `NK_SIMPLE_PATTERN` (the message alone), `NK_DETAILED_PATTERN`, `NK_SHORT_PATTERN`, `NK_ISO8601_PATTERN`, `NK_JSON_PATTERN` and others.

> [!attention] Known problem: the letter %f
> In the code, `%f` gives the microseconds and `%F` gives the name of the function. A comment in the header says the opposite, and `NK_JSON_PATTERN` uses `%f` for the function. For the function, write `%F`.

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


## Write in a file

A [[NkFileSink]] writes in the file whose path you give. With `true` as the second parameter, it erases the old content at the start; otherwise, it adds at the end. `Flush()` forces the write to the disk. `GetFileSize()` gives the size.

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


A [[NkRotatingFileSink]] changes file when the file becomes too big. You give the maximum size and the number of old files to keep. The old ones are called `.0` (the most recent), `.1`, and so on, up to the requested number: with 2, there is never a `.2`.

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


A [[NkDailyFileSink]] changes file each day, at the time you give (`NkDailyFileSink(path, hour, minute, daysKept)`).

> [!attention] Known problem: the limit is not exact
> The size is read from the disk, and a message that was just written is not always counted yet. The current file can therefore go over the limit before the rotation. Do not count on the maximum size to the byte.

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


## The global logger and the registry

So that you do not pass a logger everywhere, [[NkLog]] is one single logger for the whole program. The `logger` macro reaches it and adds the file, the line and the function of the message.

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


`Named(name)`, `Level(level)` and `Pattern(pattern)` set up the global logger and return the logger, so that you can chain the next call.

```cpp
// Named change le nom du logger global, et on peut chaîner l'appel suivant. Ce nom RESTE jusqu'au prochain Named.
logger.Named("Reseau").Info("paquet reçu : {0} octets", 512);
logger.Named("Jeu").Info("retour au nom Jeu");
```


> [!attention] Known problem: Named does not last for one message only
> The header says that the name changed by `Named` is only for the next message. In fact, the name stays until the next `Named`. Say the name you want each time, as in the example.

> [!attention] The global logger already has destinations
> At the start, [[NkLog]] writes to the console and to two files in the `logs/` folder (`app.log`, and one file per run; the last 20 are kept). In Debug, the console shows the messages from `Debug` up. In Release, it shows only `Error` and worse, on the error output. To choose yourself, call `ClearSinks()` then `AddSink(...)`, as in the example. The environment variables `NK_LOG_LEVEL` (the threshold), `NK_LOG_CONSOLE` (the console) and `NK_LOG_QUIET` (switch off the two start-up lines) set these values without rebuilding.

> [!attention] Include NkRegistry.h before NkLog.h
> The `logger` macro replaces all the words "logger" written after `NkLog.h`, even in the headers you include next. If you use the registry, include `NkRegistry.h` before `NkLog.h`. Also, do not name one of your variables `logger`.

The [[NkRegistry]] keeps loggers by their name, to find them from anywhere. `GetOrCreate(name)` returns the one that exists or creates one. `Exists`, `Get`, `Register`, `Unregister`, `SetGlobalLevel` and `FlushAll` are used to manage them.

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


## Write without slowing down: NkAsyncLogger

Writing in a file takes time. A [[NkAsyncLogger]] puts the messages in a queue and writes them in a worker thread, while your program goes on. `Start()` starts the thread, `Flush()` waits until the queue is empty, `Stop()` stops it.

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


If the queue is full, a rule says what to do (`SetOverflowPolicy`): `NK_DROP_OLDEST` throws away the oldest message, `NK_DROP_NEWEST` throws away the new one, `NK_BLOCK` makes your program wait.

Two other sinks are useful. A [[NkDistributingSink]] sends each message to several sinks. A [[NkNullSink]] keeps nothing: handy to switch a log off.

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


> [!attention] Stop the asynchronous logger before the end
> Call `Flush()` then `Stop()` before you quit. Otherwise, messages still in the queue can be lost.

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


## Going further

- The tutorial [Your first program with NKLogger](@/apprendre/nklogger-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKLogger examples](@/guides/exemples-nklogger).
- The [NKLogger reference](@/reference/system/nklogger) lists every type and function, with its signature.
