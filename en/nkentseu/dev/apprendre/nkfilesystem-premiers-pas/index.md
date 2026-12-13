# Your first program with NKFileSystem

In five steps, you build a path, you write and read a file, you walk through a directory and you are told about a change.


All the code in this tutorial is real: these are programs from `Docs/exemples/`, compiled and run each time this documentation is built. What you read under "Output" is what they printed.

Your `.jenga` looks like the one in the [NKCore tutorial](@/apprendre/nkcore-premiers-pas). It adds NKFileSystem to the list:

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKFileSystem", "NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Step 1: a path

An [[NkPath]] cuts a path into pieces without touching the disk.

```cpp
// Un NkPath découpe un chemin en morceaux. Il n'a pas besoin que le fichier existe.
NkPath chemin("D:/Jeux/MonJeu/assets/hero.texture.png");
NkPrintln("chemin : {}", chemin.CStr());
NkPrintln("dossier : {}", chemin.GetDirectory().CStr());
NkPrintln("nom : {}", chemin.GetFileName().CStr());
NkPrintln("nom sans extension : {}", chemin.GetFileNameWithoutExtension().CStr());
NkPrintln("extension : {}", chemin.GetExtension().CStr());
NkPrintln("racine : {}", chemin.GetRoot().CStr());
```


## Step 2: join a path

The `/` sign adds a piece.

```cpp
// Le signe / ajoute un morceau. Tu n'as pas à te soucier du séparateur.
NkPath base("D:/Jeux/MonJeu");
NkPath config = base / "config" / "reglages.ini";
NkPrintln("assemblé : {}", config.CStr());
// Combine fait la même chose avec deux textes.
NkPath combine = NkPath::Combine("D:/Jeux", "MonJeu/lisezmoi.txt");
NkPrintln("combiné : {}", combine.CStr());
```


## Step 3: write and read a file

[[NkFile]] writes and reads a text in a single call.

```cpp
// Le plus simple : écrire tout un texte, le relire tout entier, demander la taille.
// Sous Windows, chaque \n est écrit \r\n dans un fichier texte : le fichier a 2 octets de plus que le texte.
NkFile::WriteAllText(fichier, NkString("premiere ligne\nseconde ligne\n"));
NkPrintln("existe : {}", NkFile::Exists(fichier));
NkPrintln("taille : {} octets", NkFile::GetFileSize(fichier));
NkString texte = NkFile::ReadAllText(fichier);
NkPrintln("{} caractères lus", texte.Length());
// AppendAllText ajoute à la fin sans effacer.
NkFile::AppendAllText(fichier, NkString("troisieme ligne\n"));
NkPrintln("taille après ajout : {} octets", NkFile::GetFileSize(fichier));
```


## Step 4: walk through a directory

[[NkDirectory]] creates, lists and deletes directories.

```cpp
// Create crée un seul niveau. CreateRecursive crée aussi les dossiers manquants au-dessus.
NkPrintln("créé : {}", NkDirectory::CreateRecursive(racine / "images" / "petites"));
NkPrintln("existe : {}", NkDirectory::Exists(racine / "images"));
NkPrintln("vide : {}", NkDirectory::Empty(racine / "images" / "petites"));
```


```cpp
// GetFiles rend les noms de fichiers. Le motif * et ? filtre. Par défaut, on ne regarde que ce dossier.
NkVector<NkString> fichiers = NkDirectory::GetFiles(racine / "images", "*.png");
NkPrintln("{} fichiers png dans images", fichiers.Size());
// Avec NK_ALL_DIRECTORIES, on descend dans les sous-dossiers.
NkVector<NkString> tous = NkDirectory::GetFiles(racine, "*", NkSearchOption::NK_ALL_DIRECTORIES);
NkPrintln("{} fichiers en tout", tous.Size());
NkVector<NkString> dossiers = NkDirectory::GetDirectories(racine, "*", NkSearchOption::NK_ALL_DIRECTORIES);
NkPrintln("{} dossiers en tout", dossiers.Size());
```


## Step 5: be told about a change

An [[NkFileWatcher]] calls your code when a file changes.

```cpp
// On donne le dossier, l'écouteur, et si on veut aussi les sous-dossiers. Start() lance la surveillance.
MonEcouteur ecouteur;
NkFileWatcher surveillant(dossier, &ecouteur, false);
NkPrintln("surveillance démarrée : {}", surveillant.Start());
NkPrintln("en cours : {}", surveillant.IsWatching());

// Le fil de surveillance a besoin d'un instant pour se mettre en place : on attend 300 ms (le drapeau n'est pas signalé, l'attente dure tout le délai).
(void)ecouteur.recu.Wait(300);

// On crée un fichier dans le dossier surveillé, puis on attend l'événement (au plus deux secondes).
NkFile::WriteAllText(dossier / "nouveau.txt", NkString("bonjour"));
NkPrintln("événement reçu : {}", ecouteur.recu.Wait(2000));

surveillant.Stop();
NkPrintln("en cours après Stop : {}", surveillant.IsWatching());
```


## What next

- Read [NKFileSystem: paths, files and directories](@/manuel/system/nkfilesystem) for bytes, copying, attributes and traps.
- All the complete examples are in [The NKFileSystem examples](@/guides/exemples-nkfilesystem).
