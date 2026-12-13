# NKFileSystem : chemins, fichiers et dossiers

Construire des chemins, lire et écrire des fichiers, parcourir des dossiers, connaître les disques et être prévenu quand un fichier change.


## À quoi il sert

NKFileSystem te donne tout ce qu'il faut pour travailler avec le disque.

- **Les chemins** : [[NkPath]] découpe et assemble un chemin, sans toucher au disque.
- **Les fichiers** : [[NkFile]] lit et écrit, en une ligne ou par morceaux.
- **Les dossiers** : [[NkDirectory]] crée, liste, copie, déplace et efface.
- **Le système** : [[NkFileSystem]] donne les disques, les attributs, les dates et les liens.
- **La surveillance** : [[NkFileWatcher]] te prévient quand un fichier change.

Les noms de chemins sont écrits avec des barres obliques `/`, sur tous les systèmes. Un chemin Windows avec des barres inversées est accepté et remis en forme.

## Quand l'utiliser

- Tu veux lire un fichier de réglages : `NkFile::ReadAllText`.
- Tu veux sauver une partie : `NkFile::WriteAllBytes`.
- Tu veux lister les images d'un dossier : `NkDirectory::GetFiles`.
- Tu veux construire le chemin d'un fichier : `NkPath` et le signe `/`.
- Tu veux recharger une ressource quand elle change : [[NkFileWatcher]].

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKFileSystem"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

```cpp fragment
#include "NKFileSystem/NkPath.h"          // NkPath
#include "NKFileSystem/NkFile.h"          // NkFile
#include "NKFileSystem/NkDirectory.h"     // NkDirectory
#include "NKFileSystem/NkFileSystem.h"    // NkFileSystem
#include "NKFileSystem/NkFileWatcher.h"   // NkFileWatcher
#include "NKFileSystem/NkFileExclusive.h" // NkFileCreateExclusive

using namespace nkentseu;   // tous les noms de NKFileSystem vivent dans nkentseu
```

> [!attention] Chaque fonction existe en deux versions
> Presque toutes les fonctions acceptent un texte (`const char *`) ou un [[NkPath]]. Les deux font la même chose. Les exemples utilisent `NkPath`, qui évite les fautes de séparateur.

## Les chemins avec NkPath

Un [[NkPath]] se construit depuis un texte. Il découpe le chemin : `GetDirectory()`, `GetFileName()`, `GetFileNameWithoutExtension()`, `GetExtension()` (avec le point) et `GetRoot()`. Le fichier n'a pas besoin d'exister.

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


`IsAbsolute()`, `IsRelative()`, `HasExtension()` et `HasFileName()` répondent par oui ou non.

```cpp
// Des questions simples sur la forme du chemin.
NkPrintln("absolu : {}", chemin.IsAbsolute());
NkPrintln("relatif : {}", chemin.IsRelative());
NkPrintln("a une extension : {}", chemin.HasExtension());
NkPath relatif("assets/hero.png");
NkPrintln("assets/hero.png est relatif : {}", relatif.IsRelative());
```


Le signe `/` ajoute un morceau et rend un nouveau chemin. `NkPath::Combine` fait la même chose avec deux textes.

```cpp
// Le signe / ajoute un morceau. Tu n'as pas à te soucier du séparateur.
NkPath base("D:/Jeux/MonJeu");
NkPath config = base / "config" / "reglages.ini";
NkPrintln("assemblé : {}", config.CStr());
// Combine fait la même chose avec deux textes.
NkPath combine = NkPath::Combine("D:/Jeux", "MonJeu/lisezmoi.txt");
NkPrintln("combiné : {}", combine.CStr());
```


`Append`, `ReplaceExtension`, `ReplaceFileName` et `RemoveFileName` modifient le chemin lui-même. `GetParent()` rend le dossier au-dessus sans rien changer.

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


Quelques chemins utiles s'obtiennent sans rien construire : `NkPath::GetCurrentDirectory()` (le dossier de travail), `NkPath::GetExecutableDirectory()` (le dossier de ton programme) et `NkPath::GetTempDirectory()` (le dossier temporaire). `NkPath::LocateResource("data/fonts")` cherche une ressource livrée avec ton programme, quel que soit le dossier d'où il est lancé.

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


## Les fichiers avec NkFile

Le plus simple : tout lire ou tout écrire en un appel. `WriteAllText` efface l'ancien contenu, `AppendAllText` ajoute à la fin. `ReadAllText` lit tout. `GetFileSize` donne la taille sans ouvrir le fichier, `Exists` dit si le fichier existe.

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


> [!attention] Windows écrit deux octets par fin de ligne
> Dans un fichier texte, Windows écrit chaque fin de ligne sur deux octets (`\r\n`). La taille du fichier est donc plus grande que celle du texte. Pour avoir exactement tes octets, écris en binaire avec `WriteAllBytes`.

Pour lire ligne par ligne, ouvre un [[NkFile]]. Le second paramètre dit le mode : `NK_READ` (lecture), `NK_WRITE` (écriture, efface l'ancien contenu), `NK_APPEND` (ajout), `NK_READ_BINARY` et les modes binaires, `NK_READ_WRITE`, `NK_WRITE_READ`. Le destructeur ferme le fichier ; `Close()` le ferme tout de suite. `ReadLine()` lit une ligne, `ReadLines()` lit tout, ligne par ligne, `ReadAll()` lit le reste.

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


Pour écrire par morceaux : `WriteLine(texte)` ajoute la fin de ligne, `Write(texte)` et `Write(données, taille)` écrivent tels quels. `Flush()` force l'écriture sur le disque. `Tell()` donne la position.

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


Les fonctions « Bytes » lisent et écrivent des octets bruts, dans un `NkVector<nk_uint8>`.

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


`Seek(décalage, origine)` déplace la position. L'origine est `NK_BEGIN`, `NK_CURRENT` ou `NK_END`. `SeekToBegin()` et `SeekToEnd()` vont aux extrémités. `Read(tampon, taille)` lit des octets bruts et rend le nombre lu. `IsEOF()` dit si la fin est atteinte.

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


`Copy(source, destination)` copie, et refuse d'écraser un fichier qui existe sauf si tu passes `true` en troisième paramètre. `Move` déplace ou renomme, `Delete` efface, `MoveToTrash` envoie le fichier dans la corbeille du système.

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


## Les dossiers avec NkDirectory

`Create` crée un dossier, `CreateRecursive` crée aussi ceux qui manquent au-dessus. `Exists` dit s'il existe, `Empty` s'il est vide.

```cpp
// Create crée un seul niveau. CreateRecursive crée aussi les dossiers manquants au-dessus.
NkPrintln("créé : {}", NkDirectory::CreateRecursive(racine / "images" / "petites"));
NkPrintln("existe : {}", NkDirectory::Exists(racine / "images"));
NkPrintln("vide : {}", NkDirectory::Empty(racine / "images" / "petites"));
```


`GetFiles(chemin, motif)` rend les noms des fichiers. Le motif accepte `*` (n'importe quoi) et `?` (une lettre). Avec `NkSearchOption::NK_ALL_DIRECTORIES` en troisième paramètre, la recherche descend dans les sous-dossiers. `GetDirectories` fait pareil pour les dossiers.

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


`GetEntries` rend plus que des noms : un [[NkDirectoryEntry]] par élément, avec `Name`, `FullPath`, `IsDirectory`, `IsFile`, `IsHidden`, `Size` et `ModificationTime`.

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


`NkDirectory::Probe(chemin, seulementDossiers)` répond vite à « ce dossier contient-il quelque chose ? » : il s'arrête au premier élément trouvé. Il rend `Plein`, `Vide` ou `Illisible` (le dossier n'existe pas, ou l'accès est refusé).

```cpp
// Probe répond vite à « ce dossier contient-il quelque chose ? » sans tout lister.
NkDirectory::NkDirProbe plein = NkDirectory::Probe(racine.CStr(), false);
NkDirectory::NkDirProbe vide = NkDirectory::Probe((racine / "images" / "petites").CStr(), true);
NkDirectory::NkDirProbe absent = NkDirectory::Probe((racine / "inconnu").CStr(), false);
NkPrintln("racine : plein = {}", plein == NkDirectory::NkDirProbe::Plein);
NkPrintln("petites, sans sous-dossier : vide = {}", vide == NkDirectory::NkDirProbe::Vide);
NkPrintln("inconnu : illisible = {}", absent == NkDirectory::NkDirProbe::Illisible);
```


`Copy` copie un dossier avec son contenu (`recursive` vaut `true` par défaut, `overwrite` vaut `false`). `Move` déplace ou renomme.

```cpp
// Copy copie un dossier et son contenu. Move déplace ou renomme.
NkPrintln("copie : {}", NkDirectory::Copy(racine / "images", racine / "sauvegarde"));
NkPrintln("le fichier est dans la copie : {}", NkFile::Exists(racine / "sauvegarde" / "petites" / "c.png"));
NkPrintln("déplacement : {}", NkDirectory::Move(racine / "sauvegarde", racine / "archive"));
NkPrintln("sauvegarde existe encore : {}", NkDirectory::Exists(racine / "sauvegarde"));
NkPrintln("archive existe : {}", NkDirectory::Exists(racine / "archive"));
```


`Delete(chemin)` refuse d'effacer un dossier qui n'est pas vide. Avec `true` en second paramètre, il efface aussi le contenu : sois sûr de ton chemin. `MoveToTrash` envoie à la corbeille, et on peut revenir en arrière.

```cpp
// Delete efface un dossier. Avec true, il efface aussi son contenu. Sans, il refuse un dossier plein.
NkPrintln("effacer sans contenu : {}", NkDirectory::Delete(racine / "archive"));
NkPrintln("effacer avec contenu : {}", NkDirectory::Delete(racine / "archive", true));
NkPrintln("archive existe encore : {}", NkDirectory::Exists(racine / "archive"));
```


Des dossiers que le système connaît : `GetTempDirectory()`, `GetHomeDirectory()`, `GetCurrentDirectory()`, et `GetUserFolder(NkDirectory::NkUserFolder::Documents)` avec `Desktop`, `Documents`, `Downloads`, `Pictures`, `Music` ou `Videos`. `GetUserFolder` rend un chemin vide si le système ne connaît pas le dossier : teste-le.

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


## Le système avec NkFileSystem

`GetDrives()` liste les disques, chacun dans un [[NkDriveInfo]] (`Name`, `Label`, `Type`, `TotalSize`, `FreeSpace`, `AvailableSpace`, `IsReady`). `GetTotalSpace`, `GetFreeSpace` et `GetAvailableSpace` donnent des tailles en octets pour le disque d'un chemin.

```cpp
// Les disques de la machine, et la place sur le disque d'un chemin.
NkVector<NkDriveInfo> disques = NkFileSystem::GetDrives();
NkPrintln("au moins un disque : {}", disques.Size() > 0);
NkPrintln("espace total positif : {}", NkFileSystem::GetTotalSpace(dossier) > 0);
NkPrintln("espace libre positif : {}", NkFileSystem::GetFreeSpace(dossier) > 0);
NkPrintln("libre au plus égal au total : {}", NkFileSystem::GetFreeSpace(dossier) <= NkFileSystem::GetTotalSpace(dossier));
```


`GetFileAttributes` rend un [[NkFileAttributes]] : lecture seule, caché, système, et les trois dates (`CreationTime`, `LastAccessTime`, `LastWriteTime`). `SetReadOnly` et `SetHidden` changent un attribut (`SetHidden` ne marche que sous Windows). `GetLastWriteTime` et ses frères lisent une date seule.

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


`IsValidFileName` et `IsValidPath` contrôlent un nom ou un chemin. Ils refusent les caractères `< > : " | ? *`, les caractères de contrôle et, sous Windows, les noms réservés comme `CON`.

```cpp
// Un nom de fichier ou un chemin est-il valide pour le système ?
NkPrintln("rapport.txt : {}", NkFileSystem::IsValidFileName("rapport.txt"));
NkPrintln("rapport?.txt (un point d'interrogation) : {}", NkFileSystem::IsValidFileName("rapport?.txt"));
NkPrintln("nom vide : {}", NkFileSystem::IsValidFileName(""));
NkPrintln("chemin ordinaire : {}", NkFileSystem::IsValidPath("D:/Jeux/MonJeu"));
```


> [!attention] Problème connu : la barre oblique passe dans un nom
> `IsValidFileName("a/b.txt")` rend `true`, alors qu'un nom de fichier ne peut pas contenir de barre. Contrôle toi-même les caractères `/` et `\` si tu en as besoin.

`GetAbsolutePath` rend le chemin complet d'un chemin relatif.

> [!attention] Problème connu : GetRelativePath ne calcule rien
> `GetRelativePath(origine, cible)` rend la cible telle quelle, sans la raccourcir. N'utilise pas cette fonction pour l'instant.

```cpp
// GetAbsolutePath rend le chemin complet d'un chemin relatif.
NkString absolu = NkFileSystem::GetAbsolutePath("donnees.txt");
NkPrintln("un chemin absolu commence par la racine : {}", NkPath(absolu).IsAbsolute());
```


Autres fonctions : `GetFileSystemType` (le type du disque, par exemple `NK_NTFS`), `IsCaseSensitive`, `IsSymbolicLink`, `GetSymbolicLinkTarget` et `CreateSymbolicLink`.

### Créer un fichier seulement s'il n'existe pas

`NkFileCreateExclusive(chemin, données, taille)` crée le fichier seulement si le nom est libre. Même si deux programmes essaient en même temps, un seul réussit. Le résultat est `NK_CREATED`, `NK_ALREADY_EXISTS` ou `NK_FAILED`. C'est utile pour un fichier verrou.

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


## Être prévenu quand un fichier change

Un [[NkFileWatcher]] surveille un dossier et appelle ton code quand quelque chose change. Tu écris une classe qui hérite de [[NkFileWatcherCallback]] et tu définis `OnFileChanged`. L'événement ([[NkFileChangeEvent]]) donne le type (`NK_CREATED`, `NK_DELETED`, `NK_MODIFIED`, `NK_RENAMED`, `NK_ATTRIBUTE_CHANGED`), le chemin `Path`, et l'ancien chemin `OldPath` pour un renommage.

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


`Start()` lance la surveillance dans un fil de travail, `Stop()` l'arrête, `IsWatching()` dit l'état. Le dernier paramètre du constructeur dit si les sous-dossiers sont surveillés aussi.

> [!attention] Ton code est appelé depuis un autre fil
> `OnFileChanged` s'exécute dans le fil de la surveillance, pas dans le tien. Protège les données que tu partages (un `NkEvent` de NKThreading, ou un verrou).

> [!attention] Laisse un instant avant le premier changement
> Juste après `Start()`, la surveillance n'est pas encore prête. Un fichier créé dans la même milliseconde peut passer inaperçu. L'exemple attend 300 millisecondes avant de créer son fichier.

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


Pour un cas simple, [[NkSimpleFileWatcher]] accepte une simple fonction au lieu d'une classe.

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


## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKFileSystem](@/apprendre/nkfilesystem-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKFileSystem](@/guides/exemples-nkfilesystem).
- La [référence de NKFileSystem](@/reference/system/nkfilesystem) liste chaque type et chaque fonction, avec sa signature.
