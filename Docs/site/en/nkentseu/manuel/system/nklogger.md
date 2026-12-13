---
titre: NKLogger: write the log of your program
resume: Write messages sorted by severity, send them to the console or to files, choose the shape of the lines, and write without slowing your program down.
ordre: 60
versions: dev
cles: log logger sink console file rotation level pattern asynchronous registry trace debug info warn error
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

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

{{extrait:System/NKLogger/premier_journal#creer}}

Then, one function per level. `SetLevel` chooses the lowest level that gets through.

{{extrait:System/NKLogger/premier_journal#ecrire}}

In a message, `{0}`, `{1}`... are replaced by the arguments, in order.

{{extrait:System/NKLogger/premier_journal#arguments}}

With a threshold, the less serious messages are ignored. `ShouldLog(level)` tells if a level gets through. The `NK_OFF` threshold cuts everything.

{{extrait:System/NKLogger/premier_journal#seuil}}

> [!attention] Accents are removed
> The logger replaces accented letters by the letter without the accent: "démarre" is written "demarre" in the log. This is on purpose: a log file can be read anywhere, with no encoding problem. Write your messages knowing this.

> [!attention] Set the pattern on the logger, after AddSink
> `AddSink` gives the sink the pattern of the logger. A `SetPattern` done on the sink before `AddSink` is replaced. Write `journal.SetPattern(...)` after `journal.AddSink(...)`.

{{exemple:System/NKLogger/premier_journal}}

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

{{extrait:System/NKLogger/motifs#motif}}

{{extrait:System/NKLogger/motifs#changer}}

{{extrait:System/NKLogger/motifs#niveaux}}

Ready-made patterns exist: `NkLoggerFormatter::NK_DEFAULT_PATTERN`, `NK_SIMPLE_PATTERN` (the message alone), `NK_DETAILED_PATTERN`, `NK_SHORT_PATTERN`, `NK_ISO8601_PATTERN`, `NK_JSON_PATTERN` and others.

> [!attention] Known problem: the letter %f
> In the code, `%f` gives the microseconds and `%F` gives the name of the function. A comment in the header says the opposite, and `NK_JSON_PATTERN` uses `%f` for the function. For the function, write `%F`.

{{exemple:System/NKLogger/motifs}}

## Write in a file

A [[NkFileSink]] writes in the file whose path you give. With `true` as the second parameter, it erases the old content at the start; otherwise, it adds at the end. `Flush()` forces the write to the disk. `GetFileSize()` gives the size.

{{extrait:System/NKLogger/fichiers#fichier}}

A [[NkRotatingFileSink]] changes file when the file becomes too big. You give the maximum size and the number of old files to keep. The old ones are called `.0` (the most recent), `.1`, and so on, up to the requested number: with 2, there is never a `.2`.

{{extrait:System/NKLogger/fichiers#tournant}}

A [[NkDailyFileSink]] changes file each day, at the time you give (`NkDailyFileSink(path, hour, minute, daysKept)`).

> [!attention] Known problem: the limit is not exact
> The size is read from the disk, and a message that was just written is not always counted yet. The current file can therefore go over the limit before the rotation. Do not count on the maximum size to the byte.

{{exemple:System/NKLogger/fichiers}}

## The global logger and the registry

So that you do not pass a logger everywhere, [[NkLog]] is one single logger for the whole program. The `logger` macro reaches it and adds the file, the line and the function of the message.

{{extrait:System/NKLogger/global_et_registre#global}}

`Named(name)`, `Level(level)` and `Pattern(pattern)` set up the global logger and return the logger, so that you can chain the next call.

{{extrait:System/NKLogger/global_et_registre#chaine}}

> [!attention] Known problem: Named does not last for one message only
> The header says that the name changed by `Named` is only for the next message. In fact, the name stays until the next `Named`. Say the name you want each time, as in the example.

> [!attention] The global logger already has destinations
> At the start, [[NkLog]] writes to the console and to two files in the `logs/` folder (`app.log`, and one file per run; the last 20 are kept). In Debug, the console shows the messages from `Debug` up. In Release, it shows only `Error` and worse, on the error output. To choose yourself, call `ClearSinks()` then `AddSink(...)`, as in the example. The environment variables `NK_LOG_LEVEL` (the threshold), `NK_LOG_CONSOLE` (the console) and `NK_LOG_QUIET` (switch off the two start-up lines) set these values without rebuilding.

> [!attention] Include NkRegistry.h before NkLog.h
> The `logger` macro replaces all the words "logger" written after `NkLog.h`, even in the headers you include next. If you use the registry, include `NkRegistry.h` before `NkLog.h`. Also, do not name one of your variables `logger`.

The [[NkRegistry]] keeps loggers by their name, to find them from anywhere. `GetOrCreate(name)` returns the one that exists or creates one. `Exists`, `Get`, `Register`, `Unregister`, `SetGlobalLevel` and `FlushAll` are used to manage them.

{{extrait:System/NKLogger/global_et_registre#registre}}

{{exemple:System/NKLogger/global_et_registre}}

## Write without slowing down: NkAsyncLogger

Writing in a file takes time. A [[NkAsyncLogger]] puts the messages in a queue and writes them in a worker thread, while your program goes on. `Start()` starts the thread, `Flush()` waits until the queue is empty, `Stop()` stops it.

{{extrait:System/NKLogger/asynchrone#asynchrone}}

If the queue is full, a rule says what to do (`SetOverflowPolicy`): `NK_DROP_OLDEST` throws away the oldest message, `NK_DROP_NEWEST` throws away the new one, `NK_BLOCK` makes your program wait.

Two other sinks are useful. A [[NkDistributingSink]] sends each message to several sinks. A [[NkNullSink]] keeps nothing: handy to switch a log off.

{{extrait:System/NKLogger/asynchrone#distribuer}}

> [!attention] Stop the asynchronous logger before the end
> Call `Flush()` then `Stop()` before you quit. Otherwise, messages still in the queue can be lost.

{{exemple:System/NKLogger/asynchrone}}

## Going further

- The tutorial [Your first program with NKLogger](@/apprendre/nklogger-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKLogger examples](@/guides/exemples-nklogger).
- The [NKLogger reference](@/reference/system/nklogger) lists every type and function, with its signature.
