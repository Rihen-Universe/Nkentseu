# nkentseu::NkFile



`#include "NKFileSystem/NkFile.h"`


## Tutoriels

- Ton premier programme avec NKFileSystem
- NKFileSystem : chemins, fichiers et dossiers
- Les exemples de NKFileSystem

## Descriptions des méthodes

### NkFile

```cpp
NkFile()
```

Constructeur par défaut : fichier non ouvert.

### NkFile

```cpp
explicit NkFile(const char *path, NkFileMode mode = NkFileMode::NK_READ)
```

Constructeur avec ouverture immédiate depuis C-string.

### NkFile

```cpp
explicit NkFile(const NkPath &path, NkFileMode mode = NkFileMode::NK_READ)
```

Constructeur avec ouverture immédiate depuis NkPath.

### ~NkFile

```cpp
~NkFile()
```

Destructeur : ferme automatiquement le fichier si ouvert (RAII).

### NkFile

```cpp
NkFile(const NkFile &) = delete
```



### operator=

```cpp
NkFile &operator=(const NkFile &) = delete
```



### NkFile

```cpp
NkFile(NkFile &&other) noexcept
```

Constructeur de déplacement : transfère la propriété du descripteur.

### operator=

```cpp
NkFile &operator=(NkFile &&other) noexcept
```

Opérateur d'affectation par déplacement.

### Open

```cpp
bool Open(const char *path, NkFileMode mode = NkFileMode::NK_READ)
```

Ouvre un fichier depuis une C-string.

### Open

```cpp
bool Open(const NkPath &path, NkFileMode mode = NkFileMode::NK_READ)
```

Ouvre un fichier depuis un NkPath.

### Close

```cpp
void Close()
```

Ferme le fichier et libère le descripteur système.

### IsOpen

```cpp
bool IsOpen() const
```

Vérifie si le fichier est actuellement ouvert.

### Read

```cpp
usize Read(void *buffer, usize size)
```

Lit un bloc de données brutes depuis le fichier.

### ReadLine

```cpp
NkString ReadLine()
```

Lit une ligne de texte jusqu'au newline.

### ReadAll

```cpp
NkString ReadAll()
```

Lit l'intégralité du fichier en une seule chaîne.

### ReadLines

```cpp
NkVector<NkString> ReadLines()
```

Lit le fichier ligne par ligne dans un vecteur.

### Write

```cpp
usize Write(const void *data, usize size)
```

Écrit un bloc de données brutes dans le fichier.

### WriteLine

```cpp
bool WriteLine(const char *text)
```

Écrit une ligne de texte avec newline automatique.

### Write

```cpp
bool Write(const NkString &text)
```

Écrit une chaîne NkString dans le fichier.

### Tell

```cpp
nk_int64 Tell() const
```

Obtient la position courante du curseur de lecture/écriture.

### Seek

```cpp
bool Seek(nk_int64 offset, NkSeekOrigin origin = NkSeekOrigin::NK_BEGIN)
```

Déplace le curseur de lecture/écriture.

### SeekToBegin

```cpp
bool SeekToBegin()
```

Déplace le curseur au début du fichier.

### SeekToEnd

```cpp
bool SeekToEnd()
```

Déplace le curseur à la fin du fichier.

### GetSize

```cpp
nk_int64 GetSize() const
```

Obtient la taille totale du fichier en octets.

### Size

```cpp
nk_int64 Size() const
```

Alias vers GetSize() pour concision.

### Flush

```cpp
void Flush()
```

Force l'écriture des buffers en attente vers le disque.

### GetPath

```cpp
const NkPath &GetPath() const
```

Obtient le chemin associé au fichier.

### GetMode

```cpp
NkFileMode GetMode() const
```

Obtient le mode d'ouverture actuel.

### IsEOF

```cpp
bool IsEOF() const
```

Vérifie si la fin du fichier a été atteinte.

### Exists

```cpp
static bool Exists(const char *path)
```

Vérifie si un fichier existe sur le système.

### Exists

```cpp
static bool Exists(const NkPath &path)
```

Vérifie si un fichier existe sur le système (version NkPath).

### Delete

```cpp
static bool Delete(const char *path)
```

Supprime un fichier du système.

### Delete

```cpp
static bool Delete(const NkPath &path)
```

Supprime un fichier du système (version NkPath).

### MoveToTrash

```cpp
static bool MoveToTrash(const char *path)
```

Déplace un fichier vers la corbeille du système (annulable). Voir NkDirectory::MoveToTrash (implémentation partagée, gère fichiers et dossiers).

### MoveToTrash

```cpp
static bool MoveToTrash(const NkPath &path)
```



### Copy

```cpp
static bool Copy(const char *source, const char *dest, bool overwrite = false)
```

Copie un fichier vers une destination.

### Copy

```cpp
static bool Copy(const NkPath &source, const NkPath &dest, bool overwrite = false)
```

Copie un fichier vers une destination (version NkPath).

### Move

```cpp
static bool Move(const char *source, const char *dest)
```

Déplace/renomme un fichier.

### Move

```cpp
static bool Move(const NkPath &source, const NkPath &dest)
```

Déplace/renomme un fichier (version NkPath).

### GetFileSize

```cpp
static nk_int64 GetFileSize(const char *path)
```

Obtient la taille d'un fichier sans l'ouvrir explicitement.

### GetFileSize

```cpp
static nk_int64 GetFileSize(const NkPath &path)
```

Obtient la taille d'un fichier (version NkPath).

### ReadAllText

```cpp
static NkString ReadAllText(const char *path)
```

Lit l'intégralité d'un fichier texte en une seule opération.

### ReadAllText

```cpp
static NkString ReadAllText(const NkPath &path)
```

Lit l'intégralité d'un fichier texte (version NkPath).

### ReadAllBytes

```cpp
static NkVector<nk_uint8> ReadAllBytes(const char *path)
```

Lit l'intégralité d'un fichier binaire en un vecteur d'octets.

### ReadAllBytes

```cpp
static NkVector<nk_uint8> ReadAllBytes(const NkPath &path)
```

Lit l'intégralité d'un fichier binaire (version NkPath).

### WriteAllText

```cpp
static bool WriteAllText(const char *path, const char *text)
```

Écrit une chaîne de texte dans un fichier (overwrite).

### WriteAllText

```cpp
static bool WriteAllText(const NkPath &path, const NkString &text)
```

Écrit une chaîne de texte dans un fichier (version NkString/NkPath).

### WriteAllBytes

```cpp
static bool WriteAllBytes(const char *path, const NkVector<nk_uint8> &data)
```

Écrit un vecteur d'octets dans un fichier binaire (overwrite).

### WriteAllBytes

```cpp
static bool WriteAllBytes(const NkPath &path, const NkVector<nk_uint8> &data)
```

Écrit un vecteur d'octets dans un fichier binaire (version NkPath).

### AppendAllText

```cpp
static bool AppendAllText(const char *path, const char *text)
```

Ajoute du texte À LA FIN d'un fichier (le crée s'il manque).

### AppendAllText

```cpp
static bool AppendAllText(const NkPath &path, const NkString &text)
```

Ajoute du texte à la fin (version NkPath/NkString).

### AppendAllBytes

```cpp
static bool AppendAllBytes(const char *path, const NkVector<nk_uint8> &data)
```

Ajoute des octets À LA FIN d'un fichier binaire (le crée s'il manque).

### AppendAllBytes

```cpp
static bool AppendAllBytes(const NkPath &path, const NkVector<nk_uint8> &data)
```

Ajoute des octets à la fin (version NkPath).

### SetAndroidAssetManager

```cpp
static void SetAndroidAssetManager(void *manager)
```

Enregistre l'AAssetManager Android global (a appeler une fois au demarrage par la couche window / activity). Le pointeur est non-owning : la duree de vie est geree par Android.

### GetAndroidAssetManager

```cpp
static void *GetAndroidAssetManager()
```

Retourne le AAssetManager enregistre (peut etre nullptr).

### SetAndroidAssetSubFolder

```cpp
static void SetAndroidAssetSubFolder(const char *name)
```

Configure un sous-dossier d'application a stripper en plus du prefixe "Resources/" pour la resolution des assets Android. Exemple : pour Pong qui bundle Resources/Pong/ -> assets/, on appelle SetAndroidAssetSubFolder("Pong"). Du coup le path C++ "Resources/Pong/Textures/logo.png" sera tente, puis strip "Resources/Pong/" -> "Textures/logo.png" qui matche l'asset.

### SetHarmonyResourceManager

```cpp
static void SetHarmonyResourceManager(void *manager)
```

Enregistre le NativeResourceManager HarmonyOS global (obtenu via OH_ResourceManager_InitNativeResourceManager cote NAPI : cf. NkHarmonyOS.h / hook NkHarmonyOnNapiInitExtra). Non-owning.

### GetHarmonyResourceManager

```cpp
static void *GetHarmonyResourceManager()
```

Retourne le NativeResourceManager enregistre (peut etre nullptr).
