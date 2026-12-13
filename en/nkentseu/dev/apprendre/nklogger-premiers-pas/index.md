# Your first program with NKLogger

In five steps, you create a logger, write at several levels, choose the shape of the lines, write in a file and use the global logger.


All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKLogger to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: a logger and its console

A [[NkLogger]] receives the messages. A [[NkConsoleSink]] writes them in the console.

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


## Step 2: write at several levels

Each level has its function: `Trace`, `Debug`, `Info`, `Warn`, `Error`, `Critical`.

```cpp
journal.SetLevel(NkLogLevel::NK_TRACE); // tout laisser passer
journal.Trace("détail très fin");
journal.Debug("pour le développeur");
journal.Info("le programme démarre");
journal.Warn("attention, disque presque plein");
journal.Error("fichier introuvable");
journal.Critical("mémoire épuisée");
```


The numbered braces are replaced by your values:

```cpp
// Les accolades numérotées sont remplacées par les arguments.
journal.Info("{0} fichiers lus en {1} ms", 12, 340);
journal.Info("joueur {0} au niveau {1}", "Rihen", 7);
```


## Step 3: filter by severity

With a threshold, the less serious messages are ignored.

```cpp
// Avec un seuil, les messages moins graves sont ignorés.
journal.SetLevel(NkLogLevel::NK_WARN);
journal.Info("ce message est ignoré");
journal.Warn("ce message passe");
NkPrintln("Info passe : {}", journal.ShouldLog(NkLogLevel::NK_INFO) ? "oui" : "non");
NkPrintln("Error passe : {}", journal.ShouldLog(NkLogLevel::NK_ERROR) ? "oui" : "non");
```


## Step 4: write in a file

Add a [[NkFileSink]], and the same logger also writes in a file.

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


## Step 5: the global logger

So that you do not pass a logger everywhere, [[NkLog]] is one single logger, reached by the `logger` macro.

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


## And now

- Read [NKLogger: write the log of your program](@/manuel/system/nklogger) for the patterns, the rotating files, the asynchronous logger and the traps.
- All the complete examples are in [The NKLogger examples](@/guides/exemples-nklogger).
