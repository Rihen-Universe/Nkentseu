# NKFileSystem: paths, files and directories

Build paths, read and write files, walk through directories, know the drives and be told when a file changes.


## What it is for

NKFileSystem gives you everything you need to work with the disk.

- **Paths**: [[NkPath]] cuts and joins a path, without touching the disk.
- **Files**: [[NkFile]] reads and writes, in one line or piece by piece.
- **Directories**: [[NkDirectory]] creates, lists, copies, moves and deletes.
- **The system**: [[NkFileSystem]] gives the drives, the attributes, the dates and the links.
- **Watching**: [[NkFileWatcher]] tells you when a file changes.

Paths are written with forward slashes `/` on every system. A Windows path with backslashes is accepted and put in the same form.

## When to use it

- You want to read a settings file: `NkFile::ReadAllText`.
- You want to save a game: `NkFile::WriteAllBytes`.
- You want to list the images of a directory: `NkDirectory::GetFiles`.
- You want to build the path of a file: `NkPath` and the `/` sign.
- You want to reload a resource when it changes: [[NkFileWatcher]].

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKFileSystem"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKFileSystem/NkPath.h"          // NkPath
#include "NKFileSystem/NkFile.h"          // NkFile
#include "NKFileSystem/NkDirectory.h"     // NkDirectory
#include "NKFileSystem/NkFileSystem.h"    // NkFileSystem
#include "NKFileSystem/NkFileWatcher.h"   // NkFileWatcher
#include "NKFileSystem/NkFileExclusive.h" // NkFileCreateExclusive

using namespace nkentseu;   // all the names of NKFileSystem live in nkentseu
```

> [!attention] Each function exists in two versions
> Almost every function accepts a text (`const char *`) or an [[NkPath]]. Both do the same. The examples use `NkPath`, which avoids separator mistakes.

## Paths with NkPath

An [[NkPath]] is built from a text. It cuts the path: `GetDirectory()`, `GetFileName()`, `GetFileNameWithoutExtension()`, `GetExtension()` (with the dot) and `GetRoot()`. The file does not need to exist.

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


`IsAbsolute()`, `IsRelative()`, `HasExtension()` and `HasFileName()` answer yes or no.

```cpp
// Des questions simples sur la forme du chemin.
NkPrintln("absolu : {}", chemin.IsAbsolute());
NkPrintln("relatif : {}", chemin.IsRelative());
NkPrintln("a une extension : {}", chemin.HasExtension());
NkPath relatif("assets/hero.png");
NkPrintln("assets/hero.png est relatif : {}", relatif.IsRelative());
```


The `/` sign adds a piece and gives a new path. `NkPath::Combine` does the same with two texts.

```cpp
// Le signe / ajoute un morceau. Tu n'as pas à te soucier du séparateur.
NkPath base("D:/Jeux/MonJeu");
NkPath config = base / "config" / "reglages.ini";
NkPrintln("assemblé : {}", config.CStr());
// Combine fait la même chose avec deux textes.
NkPath combine = NkPath::Combine("D:/Jeux", "MonJeu/lisezmoi.txt");
NkPrintln("combiné : {}", combine.CStr());
```


`Append`, `ReplaceExtension`, `ReplaceFileName` and `RemoveFileName` change the path itself. `GetParent()` gives the directory above without changing anything.

```cpp
// Append, ReplaceExtension, ReplaceFileName et RemoveFileName modifient le chemin lui-même.
NkPath image("D:/Jeux/MonJeu/assets/hero.png");
image.ReplaceExtension(".jpg");
NkPrintln("autre extension : {}", image.CStr());
image.ReplaceFileName("villain.jpg");
NkPrintln("autre nom : {}", image.CStr());
// GetParent donne le chemin du dossier au-dessus.
NkPrintln("parent : {}", image.GetParent().CStr());
```


```cpp
// Un chemin Windows avec des barres obliques inversées est normalisé avec des barres obliques.
NkPath windows("D:\\Jeux\\MonJeu\\assets");
NkPrintln("normalisé : {}", windows.ToString().CStr());
```


Some useful paths come without building anything: `NkPath::GetCurrentDirectory()` (the working directory), `NkPath::GetExecutableDirectory()` (the directory of your program) and `NkPath::GetTempDirectory()` (the temporary directory). `NkPath::LocateResource("data/fonts")` looks for a resource shipped with your program, whatever the directory it is started from.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKFileSystem) : lire et construire des chemins avec NkPath, sans toucher au disque.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à chemins.attendu.

#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// Un NkPath découpe un chemin en morceaux. Il n'a pas besoin que le fichier existe.
	NkPath chemin("D:/Jeux/MonJeu/assets/hero.texture.png");
	NkPrintln("chemin : {}", chemin.CStr());
	NkPrintln("dossier : {}", chemin.GetDirectory().CStr());
	NkPrintln("nom : {}", chemin.GetFileName().CStr());
	NkPrintln("nom sans extension : {}", chemin.GetFileNameWithoutExtension().CStr());
	NkPrintln("extension : {}", chemin.GetExtension().CStr());
	NkPrintln("racine : {}", chemin.GetRoot().CStr());

	// Des questions simples sur la forme du chemin.
	NkPrintln("absolu : {}", chemin.IsAbsolute());
	NkPrintln("relatif : {}", chemin.IsRelative());
	NkPrintln("a une extension : {}", chemin.HasExtension());
	NkPath relatif("assets/hero.png");
	NkPrintln("assets/hero.png est relatif : {}", relatif.IsRelative());

	// Le signe / ajoute un morceau. Tu n'as pas à te soucier du séparateur.
	NkPath base("D:/Jeux/MonJeu");
	NkPath config = base / "config" / "reglages.ini";
	NkPrintln("assemblé : {}", config.CStr());
	// Combine fait la même chose avec deux textes.
	NkPath combine = NkPath::Combine("D:/Jeux", "MonJeu/lisezmoi.txt");
	NkPrintln("combiné : {}", combine.CStr());

	// Append, ReplaceExtension, ReplaceFileName et RemoveFileName modifient le chemin lui-même.
	NkPath image("D:/Jeux/MonJeu/assets/hero.png");
	image.ReplaceExtension(".jpg");
	NkPrintln("autre extension : {}", image.CStr());
	image.ReplaceFileName("villain.jpg");
	NkPrintln("autre nom : {}", image.CStr());
	// GetParent donne le chemin du dossier au-dessus.
	NkPrintln("parent : {}", image.GetParent().CStr());

	// Un chemin Windows avec des barres obliques inversées est normalisé avec des barres obliques.
	NkPath windows("D:\\Jeux\\MonJeu\\assets");
	NkPrintln("normalisé : {}", windows.ToString().CStr());
	return 0;
}
```

Sortie :

```text
chemin : D:/Jeux/MonJeu/assets/hero.texture.png
dossier : D:/Jeux/MonJeu/assets
nom : hero.texture.png
nom sans extension : hero.texture
extension : .png
racine : D:/
absolu : true
relatif : false
a une extension : true
assets/hero.png est relatif : true
assemblé : D:/Jeux/MonJeu/config/reglages.ini
combiné : D:/Jeux/MonJeu/lisezmoi.txt
autre extension : D:/Jeux/MonJeu/assets/hero.jpg
autre nom : D:/Jeux/MonJeu/assets/villain.jpg
parent : D:/Jeux/MonJeu/assets
normalisé : D:/Jeux/MonJeu/assets
```


## Files with NkFile

The simplest way: read or write everything in one call. `WriteAllText` erases the old content, `AppendAllText` adds at the end. `ReadAllText` reads everything. `GetFileSize` gives the size without opening the file, `Exists` tells whether the file exists.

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


> [!attention] Windows writes two bytes for each line end
> In a text file, Windows writes each line end on two bytes (`\r\n`). So the file is bigger than the text. To get exactly your bytes, write in binary with `WriteAllBytes`.

To read line by line, open an [[NkFile]]. The second parameter gives the mode: `NK_READ` (read), `NK_WRITE` (write, erases the old content), `NK_APPEND` (append), `NK_READ_BINARY` and the other binary modes, `NK_READ_WRITE`, `NK_WRITE_READ`. The destructor closes the file; `Close()` closes it right now. `ReadLine()` reads one line, `ReadLines()` reads everything line by line, `ReadAll()` reads the rest.

```cpp
// Pour lire ligne par ligne, ouvre le fichier. Le destructeur le ferme tout seul.
NkFile lecture(fichier, NkFileMode::NK_READ);
NkPrintln("ouvert : {}", lecture.IsOpen());
NkVector<NkString> lignes = lecture.ReadLines();
NkPrintln("{} lignes", lignes.Size());
for (usize i = 0; i < lignes.Size(); ++i) {
	NkPrintln("  {} : {}", i + 1, lignes[i].CStr());
}
lecture.Close();
```


To write piece by piece: `WriteLine(text)` adds the line end, `Write(text)` and `Write(data, size)` write as they are. `Flush()` forces the writing to the disk. `Tell()` gives the position.

```cpp
// Pour écrire par morceaux, ouvre en écriture. WriteLine ajoute la fin de ligne.
NkFile ecriture(dossier / "journal.txt", NkFileMode::NK_WRITE);
ecriture.WriteLine("alpha");
ecriture.WriteLine("beta");
ecriture.Flush();
NkPrintln("position : {}", ecriture.Tell());
ecriture.Close();
NkPrintln("contenu : {}", NkFile::ReadAllText(dossier / "journal.txt").CStr());
```


The "Bytes" functions read and write raw bytes, in an `NkVector<nk_uint8>`.

```cpp
// Les fonctions « Bytes » lisent et écrivent des octets bruts.
NkVector<nk_uint8> octets;
octets.PushBack(10);
octets.PushBack(20);
octets.PushBack(30);
NkFile::WriteAllBytes(dossier / "donnees.bin", octets);
NkVector<nk_uint8> relus = NkFile::ReadAllBytes(dossier / "donnees.bin");
NkPrintln("{} octets : {} {} {}", relus.Size(), static_cast<int>(relus[0]), static_cast<int>(relus[1]), static_cast<int>(relus[2]));
```


`Seek(offset, origin)` moves the position. The origin is `NK_BEGIN`, `NK_CURRENT` or `NK_END`. `SeekToBegin()` and `SeekToEnd()` go to the ends. `Read(buffer, size)` reads raw bytes and returns the number read. `IsEOF()` tells whether the end is reached.

```cpp
// Seek déplace la position de lecture, Read lit des octets bruts. Ici : on saute 1 octet, puis on en lit 2.
NkFile binaire(dossier / "donnees.bin", NkFileMode::NK_READ_BINARY);
binaire.Seek(1, NkSeekOrigin::NK_BEGIN);
nk_uint8 lus[2] = {0, 0};
usize nombre = binaire.Read(lus, 2);
NkPrintln("{} octets lus : {} {}", nombre, static_cast<int>(lus[0]), static_cast<int>(lus[1]));
NkPrintln("position : {}, taille : {}", binaire.Tell(), binaire.GetSize());
binaire.SeekToEnd();
NkPrintln("à la fin : position = taille : {}", binaire.Tell() == binaire.GetSize());
binaire.Close();
```


`Copy(source, destination)` copies, and refuses to overwrite an existing file unless you pass `true` as the third parameter. `Move` moves or renames, `Delete` deletes, `MoveToTrash` sends the file to the system trash.

```cpp
// Copier, puis effacer. Copy refuse d'écraser un fichier qui existe, sauf si tu le demandes.
NkFile::Copy(fichier, dossier / "copie.txt");
NkPrintln("copie faite : {}", NkFile::Exists(dossier / "copie.txt"));
NkPrintln("deuxième copie sans écraser : {}", NkFile::Copy(fichier, dossier / "copie.txt"));
NkPrintln("deuxième copie en écrasant : {}", NkFile::Copy(fichier, dossier / "copie.txt", true));
NkFile::Delete(dossier / "copie.txt");
NkPrintln("copie existe encore : {}", NkFile::Exists(dossier / "copie.txt"));
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKFileSystem) : lire et écrire des fichiers avec NkFile.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fichiers.attendu.
// L'exemple travaille dans un dossier temporaire à lui, qu'il efface à la fin.

#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkPath dossier = NkPath::GetTempDirectory() / "nk_doc_exemple_fichiers";
	NkDirectory::Delete(dossier, true);
	NkDirectory::CreateRecursive(dossier);
	NkPath fichier = dossier / "notes.txt";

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

	// Pour lire ligne par ligne, ouvre le fichier. Le destructeur le ferme tout seul.
	NkFile lecture(fichier, NkFileMode::NK_READ);
	NkPrintln("ouvert : {}", lecture.IsOpen());
	NkVector<NkString> lignes = lecture.ReadLines();
	NkPrintln("{} lignes", lignes.Size());
	for (usize i = 0; i < lignes.Size(); ++i) {
		NkPrintln("  {} : {}", i + 1, lignes[i].CStr());
	}
	lecture.Close();

	// Pour écrire par morceaux, ouvre en écriture. WriteLine ajoute la fin de ligne.
	NkFile ecriture(dossier / "journal.txt", NkFileMode::NK_WRITE);
	ecriture.WriteLine("alpha");
	ecriture.WriteLine("beta");
	ecriture.Flush();
	NkPrintln("position : {}", ecriture.Tell());
	ecriture.Close();
	NkPrintln("contenu : {}", NkFile::ReadAllText(dossier / "journal.txt").CStr());

	// Les fonctions « Bytes » lisent et écrivent des octets bruts.
	NkVector<nk_uint8> octets;
	octets.PushBack(10);
	octets.PushBack(20);
	octets.PushBack(30);
	NkFile::WriteAllBytes(dossier / "donnees.bin", octets);
	NkVector<nk_uint8> relus = NkFile::ReadAllBytes(dossier / "donnees.bin");
	NkPrintln("{} octets : {} {} {}", relus.Size(), static_cast<int>(relus[0]), static_cast<int>(relus[1]), static_cast<int>(relus[2]));

	// Seek déplace la position de lecture, Read lit des octets bruts. Ici : on saute 1 octet, puis on en lit 2.
	NkFile binaire(dossier / "donnees.bin", NkFileMode::NK_READ_BINARY);
	binaire.Seek(1, NkSeekOrigin::NK_BEGIN);
	nk_uint8 lus[2] = {0, 0};
	usize nombre = binaire.Read(lus, 2);
	NkPrintln("{} octets lus : {} {}", nombre, static_cast<int>(lus[0]), static_cast<int>(lus[1]));
	NkPrintln("position : {}, taille : {}", binaire.Tell(), binaire.GetSize());
	binaire.SeekToEnd();
	NkPrintln("à la fin : position = taille : {}", binaire.Tell() == binaire.GetSize());
	binaire.Close();

	// Copier, puis effacer. Copy refuse d'écraser un fichier qui existe, sauf si tu le demandes.
	NkFile::Copy(fichier, dossier / "copie.txt");
	NkPrintln("copie faite : {}", NkFile::Exists(dossier / "copie.txt"));
	NkPrintln("deuxième copie sans écraser : {}", NkFile::Copy(fichier, dossier / "copie.txt"));
	NkPrintln("deuxième copie en écrasant : {}", NkFile::Copy(fichier, dossier / "copie.txt", true));
	NkFile::Delete(dossier / "copie.txt");
	NkPrintln("copie existe encore : {}", NkFile::Exists(dossier / "copie.txt"));

	NkDirectory::Delete(dossier, true);
	return 0;
}
```

Sortie :

```text
existe : true
taille : 31 octets
29 caractères lus
taille après ajout : 48 octets
ouvert : true
3 lignes
  1 : premiere ligne
  2 : seconde ligne
  3 : troisieme ligne
position : 13
contenu : alpha
beta

3 octets : 10 20 30
2 octets lus : 20 30
position : 3, taille : 3
à la fin : position = taille : true
copie faite : true
deuxième copie sans écraser : false
deuxième copie en écrasant : true
copie existe encore : false
```


## Directories with NkDirectory

`Create` creates a directory, `CreateRecursive` also creates the ones missing above it. `Exists` tells whether it exists, `Empty` whether it is empty.

```cpp
// Create crée un seul niveau. CreateRecursive crée aussi les dossiers manquants au-dessus.
NkPrintln("créé : {}", NkDirectory::CreateRecursive(racine / "images" / "petites"));
NkPrintln("existe : {}", NkDirectory::Exists(racine / "images"));
NkPrintln("vide : {}", NkDirectory::Empty(racine / "images" / "petites"));
```


`GetFiles(path, pattern)` gives the names of the files. The pattern accepts `*` (anything) and `?` (one letter). With `NkSearchOption::NK_ALL_DIRECTORIES` as the third parameter, the search goes down into the subdirectories. `GetDirectories` does the same for directories.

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


`GetEntries` gives more than names: one [[NkDirectoryEntry]] per item, with `Name`, `FullPath`, `IsDirectory`, `IsFile`, `IsHidden`, `Size` and `ModificationTime`.

```cpp
// GetEntries rend plus : le nom, le chemin, si c'est un dossier, la taille.
NkVector<NkDirectoryEntry> entrees = NkDirectory::GetEntries(racine / "images", "*.png");
nk_int64 total = 0;
for (usize i = 0; i < entrees.Size(); ++i) {
	total += entrees[i].Size;
	NkPrintln("  {} : {} octets, fichier : {}", entrees[i].Name.CStr(), entrees[i].Size, entrees[i].IsFile);
}
NkPrintln("total : {} octets", total);
```


`NkDirectory::Probe(path, directoriesOnly)` quickly answers "does this directory hold something?": it stops at the first item found. It returns `Plein` (full), `Vide` (empty) or `Illisible` (unreadable: the directory does not exist, or access is refused).

```cpp
// Probe répond vite à « ce dossier contient-il quelque chose ? » sans tout lister.
NkDirectory::NkDirProbe plein = NkDirectory::Probe(racine.CStr(), false);
NkDirectory::NkDirProbe vide = NkDirectory::Probe((racine / "images" / "petites").CStr(), true);
NkDirectory::NkDirProbe absent = NkDirectory::Probe((racine / "inconnu").CStr(), false);
NkPrintln("racine : plein = {}", plein == NkDirectory::NkDirProbe::Plein);
NkPrintln("petites, sans sous-dossier : vide = {}", vide == NkDirectory::NkDirProbe::Vide);
NkPrintln("inconnu : illisible = {}", absent == NkDirectory::NkDirProbe::Illisible);
```


`Copy` copies a directory with its content (`recursive` is `true` by default, `overwrite` is `false`). `Move` moves or renames.

```cpp
// Copy copie un dossier et son contenu. Move déplace ou renomme.
NkPrintln("copie : {}", NkDirectory::Copy(racine / "images", racine / "sauvegarde"));
NkPrintln("le fichier est dans la copie : {}", NkFile::Exists(racine / "sauvegarde" / "petites" / "c.png"));
NkPrintln("déplacement : {}", NkDirectory::Move(racine / "sauvegarde", racine / "archive"));
NkPrintln("sauvegarde existe encore : {}", NkDirectory::Exists(racine / "sauvegarde"));
NkPrintln("archive existe : {}", NkDirectory::Exists(racine / "archive"));
```


`Delete(path)` refuses to delete a directory that is not empty. With `true` as the second parameter, it also deletes the content: be sure of your path. `MoveToTrash` sends it to the trash, and you can go back.

```cpp
// Delete efface un dossier. Avec true, il efface aussi son contenu. Sans, il refuse un dossier plein.
NkPrintln("effacer sans contenu : {}", NkDirectory::Delete(racine / "archive"));
NkPrintln("effacer avec contenu : {}", NkDirectory::Delete(racine / "archive", true));
NkPrintln("archive existe encore : {}", NkDirectory::Exists(racine / "archive"));
```


Directories that the system knows: `GetTempDirectory()`, `GetHomeDirectory()`, `GetCurrentDirectory()`, and `GetUserFolder(NkDirectory::NkUserFolder::Documents)` with `Desktop`, `Documents`, `Downloads`, `Pictures`, `Music` or `Videos`. `GetUserFolder` returns an empty path if the system does not know the folder: test it.

```cpp
// Des dossiers que le système connaît.
NkPrintln("temporaire non vide : {}", NkDirectory::GetTempDirectory().ToString().Length() > 0);
NkPrintln("dossier de l'utilisateur non vide : {}", NkDirectory::GetHomeDirectory().ToString().Length() > 0);
NkPrintln("dossier courant non vide : {}", NkDirectory::GetCurrentDirectory().ToString().Length() > 0);
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKFileSystem) : créer, parcourir, copier et effacer des dossiers avec NkDirectory.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à dossiers.attendu.
// L'exemple travaille dans un dossier temporaire à lui, qu'il efface à la fin.

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkPath racine = NkPath::GetTempDirectory() / "nk_doc_exemple_dossiers";
	NkDirectory::Delete(racine, true);

	// Create crée un seul niveau. CreateRecursive crée aussi les dossiers manquants au-dessus.
	NkPrintln("créé : {}", NkDirectory::CreateRecursive(racine / "images" / "petites"));
	NkPrintln("existe : {}", NkDirectory::Exists(racine / "images"));
	NkPrintln("vide : {}", NkDirectory::Empty(racine / "images" / "petites"));

	NkFile::WriteAllText(racine / "lisezmoi.txt", NkString("bonjour"));
	NkFile::WriteAllText(racine / "images" / "a.png", NkString("a"));
	NkFile::WriteAllText(racine / "images" / "b.png", NkString("bb"));
	NkFile::WriteAllText(racine / "images" / "petites" / "c.png", NkString("ccc"));

	// GetFiles rend les noms de fichiers. Le motif * et ? filtre. Par défaut, on ne regarde que ce dossier.
	NkVector<NkString> fichiers = NkDirectory::GetFiles(racine / "images", "*.png");
	NkPrintln("{} fichiers png dans images", fichiers.Size());
	// Avec NK_ALL_DIRECTORIES, on descend dans les sous-dossiers.
	NkVector<NkString> tous = NkDirectory::GetFiles(racine, "*", NkSearchOption::NK_ALL_DIRECTORIES);
	NkPrintln("{} fichiers en tout", tous.Size());
	NkVector<NkString> dossiers = NkDirectory::GetDirectories(racine, "*", NkSearchOption::NK_ALL_DIRECTORIES);
	NkPrintln("{} dossiers en tout", dossiers.Size());

	// GetEntries rend plus : le nom, le chemin, si c'est un dossier, la taille.
	NkVector<NkDirectoryEntry> entrees = NkDirectory::GetEntries(racine / "images", "*.png");
	nk_int64 total = 0;
	for (usize i = 0; i < entrees.Size(); ++i) {
		total += entrees[i].Size;
		NkPrintln("  {} : {} octets, fichier : {}", entrees[i].Name.CStr(), entrees[i].Size, entrees[i].IsFile);
	}
	NkPrintln("total : {} octets", total);

	// Probe répond vite à « ce dossier contient-il quelque chose ? » sans tout lister.
	NkDirectory::NkDirProbe plein = NkDirectory::Probe(racine.CStr(), false);
	NkDirectory::NkDirProbe vide = NkDirectory::Probe((racine / "images" / "petites").CStr(), true);
	NkDirectory::NkDirProbe absent = NkDirectory::Probe((racine / "inconnu").CStr(), false);
	NkPrintln("racine : plein = {}", plein == NkDirectory::NkDirProbe::Plein);
	NkPrintln("petites, sans sous-dossier : vide = {}", vide == NkDirectory::NkDirProbe::Vide);
	NkPrintln("inconnu : illisible = {}", absent == NkDirectory::NkDirProbe::Illisible);

	// Copy copie un dossier et son contenu. Move déplace ou renomme.
	NkPrintln("copie : {}", NkDirectory::Copy(racine / "images", racine / "sauvegarde"));
	NkPrintln("le fichier est dans la copie : {}", NkFile::Exists(racine / "sauvegarde" / "petites" / "c.png"));
	NkPrintln("déplacement : {}", NkDirectory::Move(racine / "sauvegarde", racine / "archive"));
	NkPrintln("sauvegarde existe encore : {}", NkDirectory::Exists(racine / "sauvegarde"));
	NkPrintln("archive existe : {}", NkDirectory::Exists(racine / "archive"));

	// Delete efface un dossier. Avec true, il efface aussi son contenu. Sans, il refuse un dossier plein.
	NkPrintln("effacer sans contenu : {}", NkDirectory::Delete(racine / "archive"));
	NkPrintln("effacer avec contenu : {}", NkDirectory::Delete(racine / "archive", true));
	NkPrintln("archive existe encore : {}", NkDirectory::Exists(racine / "archive"));

	// Des dossiers que le système connaît.
	NkPrintln("temporaire non vide : {}", NkDirectory::GetTempDirectory().ToString().Length() > 0);
	NkPrintln("dossier de l'utilisateur non vide : {}", NkDirectory::GetHomeDirectory().ToString().Length() > 0);
	NkPrintln("dossier courant non vide : {}", NkDirectory::GetCurrentDirectory().ToString().Length() > 0);

	NkDirectory::Delete(racine, true);
	return 0;
}
```

Sortie :

```text
créé : true
existe : true
vide : true
2 fichiers png dans images
4 fichiers en tout
2 dossiers en tout
  a.png : 1 octets, fichier : true
  b.png : 2 octets, fichier : true
total : 3 octets
racine : plein = true
petites, sans sous-dossier : vide = true
inconnu : illisible = true
copie : true
le fichier est dans la copie : true
déplacement : true
sauvegarde existe encore : false
archive existe : true
effacer sans contenu : false
effacer avec contenu : true
archive existe encore : false
temporaire non vide : true
dossier de l'utilisateur non vide : true
dossier courant non vide : true
```


## The system with NkFileSystem

`GetDrives()` lists the drives, each one in an [[NkDriveInfo]] (`Name`, `Label`, `Type`, `TotalSize`, `FreeSpace`, `AvailableSpace`, `IsReady`). `GetTotalSpace`, `GetFreeSpace` and `GetAvailableSpace` give sizes in bytes for the drive of a path.

```cpp
// Les disques de la machine, et la place sur le disque d'un chemin.
NkVector<NkDriveInfo> disques = NkFileSystem::GetDrives();
NkPrintln("au moins un disque : {}", disques.Size() > 0);
NkPrintln("espace total positif : {}", NkFileSystem::GetTotalSpace(dossier) > 0);
NkPrintln("espace libre positif : {}", NkFileSystem::GetFreeSpace(dossier) > 0);
NkPrintln("libre au plus égal au total : {}", NkFileSystem::GetFreeSpace(dossier) <= NkFileSystem::GetTotalSpace(dossier));
```


`GetFileAttributes` returns an [[NkFileAttributes]]: read-only, hidden, system, and the three dates (`CreationTime`, `LastAccessTime`, `LastWriteTime`). `SetReadOnly` and `SetHidden` change an attribute (`SetHidden` works only on Windows). `GetLastWriteTime` and its siblings read one date alone.

```cpp
// Les attributs d'un fichier : lecture seule, caché, et les dates.
NkFileAttributes attributs = NkFileSystem::GetFileAttributes(fichier);
NkPrintln("lecture seule : {}, caché : {}", attributs.IsReadOnly, attributs.IsHidden);
NkFileSystem::SetReadOnly(fichier, true);
NkPrintln("après SetReadOnly : {}", NkFileSystem::GetFileAttributes(fichier).IsReadOnly);
NkFileSystem::SetReadOnly(fichier, false);
NkPrintln("après SetReadOnly(false) : {}", NkFileSystem::GetFileAttributes(fichier).IsReadOnly);
NkPrintln("dernière écriture connue : {}", NkFileSystem::GetLastWriteTime(fichier) > 0);
```


`IsValidFileName` and `IsValidPath` check a name or a path. They refuse the characters `< > : " | ? *`, the control characters and, on Windows, the reserved names like `CON`.

```cpp
// Un nom de fichier ou un chemin est-il valide pour le système ?
NkPrintln("rapport.txt : {}", NkFileSystem::IsValidFileName("rapport.txt"));
NkPrintln("rapport?.txt (un point d'interrogation) : {}", NkFileSystem::IsValidFileName("rapport?.txt"));
NkPrintln("nom vide : {}", NkFileSystem::IsValidFileName(""));
NkPrintln("chemin ordinaire : {}", NkFileSystem::IsValidPath("D:/Jeux/MonJeu"));
```


> [!attention] Known problem: the slash goes through in a name
> `IsValidFileName("a/b.txt")` returns `true`, although a file name cannot hold a slash. Check the `/` and `\` characters yourself if you need it.

`GetAbsolutePath` gives the full path of a relative path.

> [!attention] Known problem: GetRelativePath computes nothing
> `GetRelativePath(origin, target)` returns the target as it is, without shortening it. Do not use this function for now.

```cpp
// GetAbsolutePath rend le chemin complet d'un chemin relatif.
NkString absolu = NkFileSystem::GetAbsolutePath("donnees.txt");
NkPrintln("un chemin absolu commence par la racine : {}", NkPath(absolu).IsAbsolute());
```


Other functions: `GetFileSystemType` (the type of the drive, for example `NK_NTFS`), `IsCaseSensitive`, `IsSymbolicLink`, `GetSymbolicLinkTarget` and `CreateSymbolicLink`.

### Create a file only if it does not exist

`NkFileCreateExclusive(path, data, size)` creates the file only if the name is free. Even if two programs try at the same time, only one succeeds. The result is `NK_CREATED`, `NK_ALREADY_EXISTS` or `NK_FAILED`. This is useful for a lock file.

```cpp
// NkFileCreateExclusive crée un fichier SEULEMENT si le nom est libre. C'est sûr même si deux programmes essaient en même temps.
const char contenu[] = "premier";
NkCreateExclusiveResult premier = NkFileCreateExclusive((dossier / "verrou.txt").CStr(), contenu, 7);
NkCreateExclusiveResult second = NkFileCreateExclusive((dossier / "verrou.txt").CStr(), contenu, 7);
NkPrintln("premier appel : créé = {}", premier == NkCreateExclusiveResult::NK_CREATED);
NkPrintln("second appel : existait déjà = {}", second == NkCreateExclusiveResult::NK_ALREADY_EXISTS);
NkPrintln("le contenu n'a pas changé : {}", NkFile::ReadAllText(dossier / "verrou.txt").CStr());
```


```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKFileSystem) : les disques, les attributs, les noms valides et la création exclusive.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à systeme.attendu.
// Les chiffres du disque changent d'une machine à l'autre : l'exemple n'affiche que des comparaisons.

#include "NKFileSystem/NkFileSystem.h"
#include "NKFileSystem/NkFileExclusive.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	NkPath dossier = NkPath::GetTempDirectory() / "nk_doc_exemple_systeme";
	NkDirectory::Delete(dossier, true);
	NkDirectory::CreateRecursive(dossier);
	NkPath fichier = dossier / "donnees.txt";
	NkFile::WriteAllText(fichier, NkString("12345"));

	// Les disques de la machine, et la place sur le disque d'un chemin.
	NkVector<NkDriveInfo> disques = NkFileSystem::GetDrives();
	NkPrintln("au moins un disque : {}", disques.Size() > 0);
	NkPrintln("espace total positif : {}", NkFileSystem::GetTotalSpace(dossier) > 0);
	NkPrintln("espace libre positif : {}", NkFileSystem::GetFreeSpace(dossier) > 0);
	NkPrintln("libre au plus égal au total : {}", NkFileSystem::GetFreeSpace(dossier) <= NkFileSystem::GetTotalSpace(dossier));

	// Les attributs d'un fichier : lecture seule, caché, et les dates.
	NkFileAttributes attributs = NkFileSystem::GetFileAttributes(fichier);
	NkPrintln("lecture seule : {}, caché : {}", attributs.IsReadOnly, attributs.IsHidden);
	NkFileSystem::SetReadOnly(fichier, true);
	NkPrintln("après SetReadOnly : {}", NkFileSystem::GetFileAttributes(fichier).IsReadOnly);
	NkFileSystem::SetReadOnly(fichier, false);
	NkPrintln("après SetReadOnly(false) : {}", NkFileSystem::GetFileAttributes(fichier).IsReadOnly);
	NkPrintln("dernière écriture connue : {}", NkFileSystem::GetLastWriteTime(fichier) > 0);

	// Un nom de fichier ou un chemin est-il valide pour le système ?
	NkPrintln("rapport.txt : {}", NkFileSystem::IsValidFileName("rapport.txt"));
	NkPrintln("rapport?.txt (un point d'interrogation) : {}", NkFileSystem::IsValidFileName("rapport?.txt"));
	NkPrintln("nom vide : {}", NkFileSystem::IsValidFileName(""));
	NkPrintln("chemin ordinaire : {}", NkFileSystem::IsValidPath("D:/Jeux/MonJeu"));

	// GetAbsolutePath rend le chemin complet d'un chemin relatif.
	NkString absolu = NkFileSystem::GetAbsolutePath("donnees.txt");
	NkPrintln("un chemin absolu commence par la racine : {}", NkPath(absolu).IsAbsolute());

	// NkFileCreateExclusive crée un fichier SEULEMENT si le nom est libre. C'est sûr même si deux programmes essaient en même temps.
	const char contenu[] = "premier";
	NkCreateExclusiveResult premier = NkFileCreateExclusive((dossier / "verrou.txt").CStr(), contenu, 7);
	NkCreateExclusiveResult second = NkFileCreateExclusive((dossier / "verrou.txt").CStr(), contenu, 7);
	NkPrintln("premier appel : créé = {}", premier == NkCreateExclusiveResult::NK_CREATED);
	NkPrintln("second appel : existait déjà = {}", second == NkCreateExclusiveResult::NK_ALREADY_EXISTS);
	NkPrintln("le contenu n'a pas changé : {}", NkFile::ReadAllText(dossier / "verrou.txt").CStr());

	NkDirectory::Delete(dossier, true);
	return 0;
}
```

Sortie :

```text
au moins un disque : true
espace total positif : true
espace libre positif : true
libre au plus égal au total : true
lecture seule : false, caché : false
après SetReadOnly : true
après SetReadOnly(false) : false
dernière écriture connue : true
rapport.txt : true
rapport?.txt (un point d'interrogation) : false
nom vide : false
chemin ordinaire : true
un chemin absolu commence par la racine : true
premier appel : créé = true
second appel : existait déjà = true
le contenu n'a pas changé : premier
```


## Be told when a file changes

An [[NkFileWatcher]] watches a directory and calls your code when something changes. You write a class that inherits from [[NkFileWatcherCallback]] and you define `OnFileChanged`. The event ([[NkFileChangeEvent]]) gives the type (`NK_CREATED`, `NK_DELETED`, `NK_MODIFIED`, `NK_RENAMED`, `NK_ATTRIBUTE_CHANGED`), the path `Path`, and the old path `OldPath` for a rename.

```cpp
// Pour recevoir les changements, tu écris une classe qui hérite de NkFileWatcherCallback.
// OnFileChanged est appelée depuis un autre fil : ne touche pas à tes données sans précaution.
class MonEcouteur : public NkFileWatcherCallback {
	public:
		threading::NkEvent recu;   // un drapeau qu'on peut attendre, sûr entre deux fils
		void OnFileChanged(const NkFileChangeEvent &evenement) override {
			(void)evenement;
			recu.Set();
		}
};
```


`Start()` starts the watching in a worker thread, `Stop()` stops it, `IsWatching()` tells the state. The last parameter of the constructor says whether the subdirectories are watched too.

> [!attention] Your code is called from another thread
> `OnFileChanged` runs in the watching thread, not in yours. Protect the data you share (an `NkEvent` from NKThreading, or a lock).

> [!attention] Leave a moment before the first change
> Right after `Start()`, the watching is not ready yet. A file created within the same millisecond can go unnoticed. The example waits 300 milliseconds before it creates its file.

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


For a simple case, [[NkSimpleFileWatcher]] accepts a plain function instead of a class.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKFileSystem) : être prévenu quand un fichier change, avec NkFileWatcher.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à surveillance.attendu.
// Le système prévient dans un fil à lui : l'exemple attend un peu (NkEvent), puis affiche si l'événement est arrivé.

#include "NKFileSystem/NkFileWatcher.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkString.h"
#include "NKThreading/Synchronization/NkEvent.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Pour recevoir les changements, tu écris une classe qui hérite de NkFileWatcherCallback.
// OnFileChanged est appelée depuis un autre fil : ne touche pas à tes données sans précaution.
class MonEcouteur : public NkFileWatcherCallback {
	public:
		threading::NkEvent recu;   // un drapeau qu'on peut attendre, sûr entre deux fils
		void OnFileChanged(const NkFileChangeEvent &evenement) override {
			(void)evenement;
			recu.Set();
		}
};

int main() {
	NkPath dossier = NkPath::GetTempDirectory() / "nk_doc_exemple_surveillance";
	NkDirectory::Delete(dossier, true);
	NkDirectory::CreateRecursive(dossier);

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

	NkDirectory::Delete(dossier, true);
	return 0;
}
```

Sortie :

```text
surveillance démarrée : true
en cours : true
événement reçu : true
en cours après Stop : false
```


## Going further

- The tutorial [Your first program with NKFileSystem](@/apprendre/nkfilesystem-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKFileSystem examples](@/guides/exemples-nkfilesystem).
- The [NKFileSystem reference](@/reference/system/nkfilesystem) lists every type and every function, with its signature.
