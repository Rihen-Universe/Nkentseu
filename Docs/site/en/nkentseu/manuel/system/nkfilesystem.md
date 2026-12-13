---
titre: NKFileSystem: paths, files and directories
resume: Build paths, read and write files, walk through directories, know the drives and be told when a file changes.
ordre: 80
versions: dev
cles: file directory path disk read write copy watcher temporary attributes
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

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

{{extrait:System/NKFileSystem/chemins#decouper}}

`IsAbsolute()`, `IsRelative()`, `HasExtension()` and `HasFileName()` answer yes or no.

{{extrait:System/NKFileSystem/chemins#questions}}

The `/` sign adds a piece and gives a new path. `NkPath::Combine` does the same with two texts.

{{extrait:System/NKFileSystem/chemins#assembler}}

`Append`, `ReplaceExtension`, `ReplaceFileName` and `RemoveFileName` change the path itself. `GetParent()` gives the directory above without changing anything.

{{extrait:System/NKFileSystem/chemins#modifier}}

{{extrait:System/NKFileSystem/chemins#normaliser}}

Some useful paths come without building anything: `NkPath::GetCurrentDirectory()` (the working directory), `NkPath::GetExecutableDirectory()` (the directory of your program) and `NkPath::GetTempDirectory()` (the temporary directory). `NkPath::LocateResource("data/fonts")` looks for a resource shipped with your program, whatever the directory it is started from.

{{exemple:System/NKFileSystem/chemins}}

## Files with NkFile

The simplest way: read or write everything in one call. `WriteAllText` erases the old content, `AppendAllText` adds at the end. `ReadAllText` reads everything. `GetFileSize` gives the size without opening the file, `Exists` tells whether the file exists.

{{extrait:System/NKFileSystem/fichiers#tout_d_un_coup}}

> [!attention] Windows writes two bytes for each line end
> In a text file, Windows writes each line end on two bytes (`\r\n`). So the file is bigger than the text. To get exactly your bytes, write in binary with `WriteAllBytes`.

To read line by line, open an [[NkFile]]. The second parameter gives the mode: `NK_READ` (read), `NK_WRITE` (write, erases the old content), `NK_APPEND` (append), `NK_READ_BINARY` and the other binary modes, `NK_READ_WRITE`, `NK_WRITE_READ`. The destructor closes the file; `Close()` closes it right now. `ReadLine()` reads one line, `ReadLines()` reads everything line by line, `ReadAll()` reads the rest.

{{extrait:System/NKFileSystem/fichiers#ligne_par_ligne}}

To write piece by piece: `WriteLine(text)` adds the line end, `Write(text)` and `Write(data, size)` write as they are. `Flush()` forces the writing to the disk. `Tell()` gives the position.

{{extrait:System/NKFileSystem/fichiers#ecrire}}

The "Bytes" functions read and write raw bytes, in an `NkVector<nk_uint8>`.

{{extrait:System/NKFileSystem/fichiers#octets}}

`Seek(offset, origin)` moves the position. The origin is `NK_BEGIN`, `NK_CURRENT` or `NK_END`. `SeekToBegin()` and `SeekToEnd()` go to the ends. `Read(buffer, size)` reads raw bytes and returns the number read. `IsEOF()` tells whether the end is reached.

{{extrait:System/NKFileSystem/fichiers#position}}

`Copy(source, destination)` copies, and refuses to overwrite an existing file unless you pass `true` as the third parameter. `Move` moves or renames, `Delete` deletes, `MoveToTrash` sends the file to the system trash.

{{extrait:System/NKFileSystem/fichiers#copier}}

{{exemple:System/NKFileSystem/fichiers}}

## Directories with NkDirectory

`Create` creates a directory, `CreateRecursive` also creates the ones missing above it. `Exists` tells whether it exists, `Empty` whether it is empty.

{{extrait:System/NKFileSystem/dossiers#creer}}

`GetFiles(path, pattern)` gives the names of the files. The pattern accepts `*` (anything) and `?` (one letter). With `NkSearchOption::NK_ALL_DIRECTORIES` as the third parameter, the search goes down into the subdirectories. `GetDirectories` does the same for directories.

{{extrait:System/NKFileSystem/dossiers#lister}}

`GetEntries` gives more than names: one [[NkDirectoryEntry]] per item, with `Name`, `FullPath`, `IsDirectory`, `IsFile`, `IsHidden`, `Size` and `ModificationTime`.

{{extrait:System/NKFileSystem/dossiers#entrees}}

`NkDirectory::Probe(path, directoriesOnly)` quickly answers "does this directory hold something?": it stops at the first item found. It returns `Plein` (full), `Vide` (empty) or `Illisible` (unreadable: the directory does not exist, or access is refused).

{{extrait:System/NKFileSystem/dossiers#question_rapide}}

`Copy` copies a directory with its content (`recursive` is `true` by default, `overwrite` is `false`). `Move` moves or renames.

{{extrait:System/NKFileSystem/dossiers#copier_deplacer}}

`Delete(path)` refuses to delete a directory that is not empty. With `true` as the second parameter, it also deletes the content: be sure of your path. `MoveToTrash` sends it to the trash, and you can go back.

{{extrait:System/NKFileSystem/dossiers#effacer}}

Directories that the system knows: `GetTempDirectory()`, `GetHomeDirectory()`, `GetCurrentDirectory()`, and `GetUserFolder(NkDirectory::NkUserFolder::Documents)` with `Desktop`, `Documents`, `Downloads`, `Pictures`, `Music` or `Videos`. `GetUserFolder` returns an empty path if the system does not know the folder: test it.

{{extrait:System/NKFileSystem/dossiers#usuels}}

{{exemple:System/NKFileSystem/dossiers}}

## The system with NkFileSystem

`GetDrives()` lists the drives, each one in an [[NkDriveInfo]] (`Name`, `Label`, `Type`, `TotalSize`, `FreeSpace`, `AvailableSpace`, `IsReady`). `GetTotalSpace`, `GetFreeSpace` and `GetAvailableSpace` give sizes in bytes for the drive of a path.

{{extrait:System/NKFileSystem/systeme#disques}}

`GetFileAttributes` returns an [[NkFileAttributes]]: read-only, hidden, system, and the three dates (`CreationTime`, `LastAccessTime`, `LastWriteTime`). `SetReadOnly` and `SetHidden` change an attribute (`SetHidden` works only on Windows). `GetLastWriteTime` and its siblings read one date alone.

{{extrait:System/NKFileSystem/systeme#attributs}}

`IsValidFileName` and `IsValidPath` check a name or a path. They refuse the characters `< > : " | ? *`, the control characters and, on Windows, the reserved names like `CON`.

{{extrait:System/NKFileSystem/systeme#noms}}

> [!attention] Known problem: the slash goes through in a name
> `IsValidFileName("a/b.txt")` returns `true`, although a file name cannot hold a slash. Check the `/` and `\` characters yourself if you need it.

`GetAbsolutePath` gives the full path of a relative path.

> [!attention] Known problem: GetRelativePath computes nothing
> `GetRelativePath(origin, target)` returns the target as it is, without shortening it. Do not use this function for now.

{{extrait:System/NKFileSystem/systeme#absolu}}

Other functions: `GetFileSystemType` (the type of the drive, for example `NK_NTFS`), `IsCaseSensitive`, `IsSymbolicLink`, `GetSymbolicLinkTarget` and `CreateSymbolicLink`.

### Create a file only if it does not exist

`NkFileCreateExclusive(path, data, size)` creates the file only if the name is free. Even if two programs try at the same time, only one succeeds. The result is `NK_CREATED`, `NK_ALREADY_EXISTS` or `NK_FAILED`. This is useful for a lock file.

{{extrait:System/NKFileSystem/systeme#exclusif}}

{{exemple:System/NKFileSystem/systeme}}

## Be told when a file changes

An [[NkFileWatcher]] watches a directory and calls your code when something changes. You write a class that inherits from [[NkFileWatcherCallback]] and you define `OnFileChanged`. The event ([[NkFileChangeEvent]]) gives the type (`NK_CREATED`, `NK_DELETED`, `NK_MODIFIED`, `NK_RENAMED`, `NK_ATTRIBUTE_CHANGED`), the path `Path`, and the old path `OldPath` for a rename.

{{extrait:System/NKFileSystem/surveillance#ecouteur}}

`Start()` starts the watching in a worker thread, `Stop()` stops it, `IsWatching()` tells the state. The last parameter of the constructor says whether the subdirectories are watched too.

> [!attention] Your code is called from another thread
> `OnFileChanged` runs in the watching thread, not in yours. Protect the data you share (an `NkEvent` from NKThreading, or a lock).

> [!attention] Leave a moment before the first change
> Right after `Start()`, the watching is not ready yet. A file created within the same millisecond can go unnoticed. The example waits 300 milliseconds before it creates its file.

{{extrait:System/NKFileSystem/surveillance#surveiller}}

For a simple case, [[NkSimpleFileWatcher]] accepts a plain function instead of a class.

{{exemple:System/NKFileSystem/surveillance}}

## Going further

- The tutorial [Your first program with NKFileSystem](@/apprendre/nkfilesystem-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKFileSystem examples](@/guides/exemples-nkfilesystem).
- The [NKFileSystem reference](@/reference/system/nkfilesystem) lists every type and every function, with its signature.
