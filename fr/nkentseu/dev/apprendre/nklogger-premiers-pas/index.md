# Ton premier programme avec NKLogger

En cinq étapes, tu crées un logger, tu écris à plusieurs niveaux, tu choisis la forme des lignes, tu écris dans un fichier et tu utilises le logger global.


Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKLogger à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : un logger et sa console

Un [[NkLogger]] reçoit les messages. Un [[NkConsoleSink]] les écrit dans la console.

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


## Étape 2 : écrire à plusieurs niveaux

Chaque niveau a sa fonction : `Trace`, `Debug`, `Info`, `Warn`, `Error`, `Critical`.

```cpp
journal.SetLevel(NkLogLevel::NK_TRACE); // tout laisser passer
journal.Trace("détail très fin");
journal.Debug("pour le développeur");
journal.Info("le programme démarre");
journal.Warn("attention, disque presque plein");
journal.Error("fichier introuvable");
journal.Critical("mémoire épuisée");
```


Les accolades numérotées sont remplacées par tes valeurs :

```cpp
// Les accolades numérotées sont remplacées par les arguments.
journal.Info("{0} fichiers lus en {1} ms", 12, 340);
journal.Info("joueur {0} au niveau {1}", "Rihen", 7);
```


## Étape 3 : filtrer par gravité

Avec un seuil, les messages moins graves sont ignorés.

```cpp
// Avec un seuil, les messages moins graves sont ignorés.
journal.SetLevel(NkLogLevel::NK_WARN);
journal.Info("ce message est ignoré");
journal.Warn("ce message passe");
NkPrintln("Info passe : {}", journal.ShouldLog(NkLogLevel::NK_INFO) ? "oui" : "non");
NkPrintln("Error passe : {}", journal.ShouldLog(NkLogLevel::NK_ERROR) ? "oui" : "non");
```


## Étape 4 : écrire dans un fichier

Ajoute un [[NkFileSink]], et le même logger écrit aussi dans un fichier.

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


## Étape 5 : le logger global

Pour ne pas passer un logger partout, [[NkLog]] est un logger unique, atteint par la macro `logger`.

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


## Et maintenant

- Lis [NKLogger : écrire le journal de ton programme](@/manuel/system/nklogger) pour les motifs, les fichiers qui tournent, le logger asynchrone et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKLogger](@/guides/exemples-nklogger).
