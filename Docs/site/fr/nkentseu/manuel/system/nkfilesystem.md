---
titre: NKFileSystem : chemins, fichiers et dossiers
resume: Construire des chemins, lire et écrire des fichiers, parcourir des dossiers, connaître les disques et être prévenu quand un fichier change.
ordre: 80
versions: dev
cles: fichier dossier chemin path file directory disque lecture écriture copie surveillance watcher temporaire attributs
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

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

{{extrait:System/NKFileSystem/chemins#decouper}}

`IsAbsolute()`, `IsRelative()`, `HasExtension()` et `HasFileName()` répondent par oui ou non.

{{extrait:System/NKFileSystem/chemins#questions}}

Le signe `/` ajoute un morceau et rend un nouveau chemin. `NkPath::Combine` fait la même chose avec deux textes.

{{extrait:System/NKFileSystem/chemins#assembler}}

`Append`, `ReplaceExtension`, `ReplaceFileName` et `RemoveFileName` modifient le chemin lui-même. `GetParent()` rend le dossier au-dessus sans rien changer.

{{extrait:System/NKFileSystem/chemins#modifier}}

{{extrait:System/NKFileSystem/chemins#normaliser}}

Quelques chemins utiles s'obtiennent sans rien construire : `NkPath::GetCurrentDirectory()` (le dossier de travail), `NkPath::GetExecutableDirectory()` (le dossier de ton programme) et `NkPath::GetTempDirectory()` (le dossier temporaire). `NkPath::LocateResource("data/fonts")` cherche une ressource livrée avec ton programme, quel que soit le dossier d'où il est lancé.

{{exemple:System/NKFileSystem/chemins}}

## Les fichiers avec NkFile

Le plus simple : tout lire ou tout écrire en un appel. `WriteAllText` efface l'ancien contenu, `AppendAllText` ajoute à la fin. `ReadAllText` lit tout. `GetFileSize` donne la taille sans ouvrir le fichier, `Exists` dit si le fichier existe.

{{extrait:System/NKFileSystem/fichiers#tout_d_un_coup}}

> [!attention] Windows écrit deux octets par fin de ligne
> Dans un fichier texte, Windows écrit chaque fin de ligne sur deux octets (`\r\n`). La taille du fichier est donc plus grande que celle du texte. Pour avoir exactement tes octets, écris en binaire avec `WriteAllBytes`.

Pour lire ligne par ligne, ouvre un [[NkFile]]. Le second paramètre dit le mode : `NK_READ` (lecture), `NK_WRITE` (écriture, efface l'ancien contenu), `NK_APPEND` (ajout), `NK_READ_BINARY` et les modes binaires, `NK_READ_WRITE`, `NK_WRITE_READ`. Le destructeur ferme le fichier ; `Close()` le ferme tout de suite. `ReadLine()` lit une ligne, `ReadLines()` lit tout, ligne par ligne, `ReadAll()` lit le reste.

{{extrait:System/NKFileSystem/fichiers#ligne_par_ligne}}

Pour écrire par morceaux : `WriteLine(texte)` ajoute la fin de ligne, `Write(texte)` et `Write(données, taille)` écrivent tels quels. `Flush()` force l'écriture sur le disque. `Tell()` donne la position.

{{extrait:System/NKFileSystem/fichiers#ecrire}}

Les fonctions « Bytes » lisent et écrivent des octets bruts, dans un `NkVector<nk_uint8>`.

{{extrait:System/NKFileSystem/fichiers#octets}}

`Seek(décalage, origine)` déplace la position. L'origine est `NK_BEGIN`, `NK_CURRENT` ou `NK_END`. `SeekToBegin()` et `SeekToEnd()` vont aux extrémités. `Read(tampon, taille)` lit des octets bruts et rend le nombre lu. `IsEOF()` dit si la fin est atteinte.

{{extrait:System/NKFileSystem/fichiers#position}}

`Copy(source, destination)` copie, et refuse d'écraser un fichier qui existe sauf si tu passes `true` en troisième paramètre. `Move` déplace ou renomme, `Delete` efface, `MoveToTrash` envoie le fichier dans la corbeille du système.

{{extrait:System/NKFileSystem/fichiers#copier}}

{{exemple:System/NKFileSystem/fichiers}}

## Les dossiers avec NkDirectory

`Create` crée un dossier, `CreateRecursive` crée aussi ceux qui manquent au-dessus. `Exists` dit s'il existe, `Empty` s'il est vide.

{{extrait:System/NKFileSystem/dossiers#creer}}

`GetFiles(chemin, motif)` rend les noms des fichiers. Le motif accepte `*` (n'importe quoi) et `?` (une lettre). Avec `NkSearchOption::NK_ALL_DIRECTORIES` en troisième paramètre, la recherche descend dans les sous-dossiers. `GetDirectories` fait pareil pour les dossiers.

{{extrait:System/NKFileSystem/dossiers#lister}}

`GetEntries` rend plus que des noms : un [[NkDirectoryEntry]] par élément, avec `Name`, `FullPath`, `IsDirectory`, `IsFile`, `IsHidden`, `Size` et `ModificationTime`.

{{extrait:System/NKFileSystem/dossiers#entrees}}

`NkDirectory::Probe(chemin, seulementDossiers)` répond vite à « ce dossier contient-il quelque chose ? » : il s'arrête au premier élément trouvé. Il rend `Plein`, `Vide` ou `Illisible` (le dossier n'existe pas, ou l'accès est refusé).

{{extrait:System/NKFileSystem/dossiers#question_rapide}}

`Copy` copie un dossier avec son contenu (`recursive` vaut `true` par défaut, `overwrite` vaut `false`). `Move` déplace ou renomme.

{{extrait:System/NKFileSystem/dossiers#copier_deplacer}}

`Delete(chemin)` refuse d'effacer un dossier qui n'est pas vide. Avec `true` en second paramètre, il efface aussi le contenu : sois sûr de ton chemin. `MoveToTrash` envoie à la corbeille, et on peut revenir en arrière.

{{extrait:System/NKFileSystem/dossiers#effacer}}

Des dossiers que le système connaît : `GetTempDirectory()`, `GetHomeDirectory()`, `GetCurrentDirectory()`, et `GetUserFolder(NkDirectory::NkUserFolder::Documents)` avec `Desktop`, `Documents`, `Downloads`, `Pictures`, `Music` ou `Videos`. `GetUserFolder` rend un chemin vide si le système ne connaît pas le dossier : teste-le.

{{extrait:System/NKFileSystem/dossiers#usuels}}

{{exemple:System/NKFileSystem/dossiers}}

## Le système avec NkFileSystem

`GetDrives()` liste les disques, chacun dans un [[NkDriveInfo]] (`Name`, `Label`, `Type`, `TotalSize`, `FreeSpace`, `AvailableSpace`, `IsReady`). `GetTotalSpace`, `GetFreeSpace` et `GetAvailableSpace` donnent des tailles en octets pour le disque d'un chemin.

{{extrait:System/NKFileSystem/systeme#disques}}

`GetFileAttributes` rend un [[NkFileAttributes]] : lecture seule, caché, système, et les trois dates (`CreationTime`, `LastAccessTime`, `LastWriteTime`). `SetReadOnly` et `SetHidden` changent un attribut (`SetHidden` ne marche que sous Windows). `GetLastWriteTime` et ses frères lisent une date seule.

{{extrait:System/NKFileSystem/systeme#attributs}}

`IsValidFileName` et `IsValidPath` contrôlent un nom ou un chemin. Ils refusent les caractères `< > : " | ? *`, les caractères de contrôle et, sous Windows, les noms réservés comme `CON`.

{{extrait:System/NKFileSystem/systeme#noms}}

> [!attention] Problème connu : la barre oblique passe dans un nom
> `IsValidFileName("a/b.txt")` rend `true`, alors qu'un nom de fichier ne peut pas contenir de barre. Contrôle toi-même les caractères `/` et `\` si tu en as besoin.

`GetAbsolutePath` rend le chemin complet d'un chemin relatif.

> [!attention] Problème connu : GetRelativePath ne calcule rien
> `GetRelativePath(origine, cible)` rend la cible telle quelle, sans la raccourcir. N'utilise pas cette fonction pour l'instant.

{{extrait:System/NKFileSystem/systeme#absolu}}

Autres fonctions : `GetFileSystemType` (le type du disque, par exemple `NK_NTFS`), `IsCaseSensitive`, `IsSymbolicLink`, `GetSymbolicLinkTarget` et `CreateSymbolicLink`.

### Créer un fichier seulement s'il n'existe pas

`NkFileCreateExclusive(chemin, données, taille)` crée le fichier seulement si le nom est libre. Même si deux programmes essaient en même temps, un seul réussit. Le résultat est `NK_CREATED`, `NK_ALREADY_EXISTS` ou `NK_FAILED`. C'est utile pour un fichier verrou.

{{extrait:System/NKFileSystem/systeme#exclusif}}

{{exemple:System/NKFileSystem/systeme}}

## Être prévenu quand un fichier change

Un [[NkFileWatcher]] surveille un dossier et appelle ton code quand quelque chose change. Tu écris une classe qui hérite de [[NkFileWatcherCallback]] et tu définis `OnFileChanged`. L'événement ([[NkFileChangeEvent]]) donne le type (`NK_CREATED`, `NK_DELETED`, `NK_MODIFIED`, `NK_RENAMED`, `NK_ATTRIBUTE_CHANGED`), le chemin `Path`, et l'ancien chemin `OldPath` pour un renommage.

{{extrait:System/NKFileSystem/surveillance#ecouteur}}

`Start()` lance la surveillance dans un fil de travail, `Stop()` l'arrête, `IsWatching()` dit l'état. Le dernier paramètre du constructeur dit si les sous-dossiers sont surveillés aussi.

> [!attention] Ton code est appelé depuis un autre fil
> `OnFileChanged` s'exécute dans le fil de la surveillance, pas dans le tien. Protège les données que tu partages (un `NkEvent` de NKThreading, ou un verrou).

> [!attention] Laisse un instant avant le premier changement
> Juste après `Start()`, la surveillance n'est pas encore prête. Un fichier créé dans la même milliseconde peut passer inaperçu. L'exemple attend 300 millisecondes avant de créer son fichier.

{{extrait:System/NKFileSystem/surveillance#surveiller}}

Pour un cas simple, [[NkSimpleFileWatcher]] accepte une simple fonction au lieu d'une classe.

{{exemple:System/NKFileSystem/surveillance}}

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKFileSystem](@/apprendre/nkfilesystem-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKFileSystem](@/guides/exemples-nkfilesystem).
- La [référence de NKFileSystem](@/reference/system/nkfilesystem) liste chaque type et chaque fonction, avec sa signature.
