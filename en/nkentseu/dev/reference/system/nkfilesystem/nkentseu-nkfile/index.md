# nkentseu::NkFile



`#include "NKFileSystem/NkFile.h"`


## Tutorials

- Your first program with NKFileSystem
- NKFileSystem: paths, files and directories
- The NKFileSystem examples

## Method descriptions

### NkFile

```cpp
NkFile()
```

Default constructor: file not open.

### NkFile

```cpp
explicit NkFile(const char *path, NkFileMode mode = NkFileMode::NK_READ)
```

Constructor that opens the file at once, from a C string.

### NkFile

```cpp
explicit NkFile(const NkPath &path, NkFileMode mode = NkFileMode::NK_READ)
```

Constructor that opens the file at once, from an NkPath.

### ~NkFile

```cpp
~NkFile()
```

Destructor: closes the file automatically if it is open (RAII).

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

Move constructor: takes over the descriptor.

### operator=

```cpp
NkFile &operator=(NkFile &&other) noexcept
```

Move assignment operator.

### Open

```cpp
bool Open(const char *path, NkFileMode mode = NkFileMode::NK_READ)
```

Opens a file from a C string.

### Open

```cpp
bool Open(const NkPath &path, NkFileMode mode = NkFileMode::NK_READ)
```

Opens a file from an NkPath.

### Close

```cpp
void Close()
```

Closes the file and frees the system descriptor.

### IsOpen

```cpp
bool IsOpen() const
```

Checks whether the file is currently open.

### Read

```cpp
usize Read(void *buffer, usize size)
```

Reads a block of raw data from the file.

### ReadLine

```cpp
NkString ReadLine()
```

Reads a line of text up to the newline.

### ReadAll

```cpp
NkString ReadAll()
```

Reads the whole file into a single string.

### ReadLines

```cpp
NkVector<NkString> ReadLines()
```

Reads the file line by line into a vector.

### Write

```cpp
usize Write(const void *data, usize size)
```

Writes a block of raw data into the file.

### WriteLine

```cpp
bool WriteLine(const char *text)
```

Writes a line of text with an automatic newline.

### Write

```cpp
bool Write(const NkString &text)
```

Writes an NkString into the file.

### Tell

```cpp
nk_int64 Tell() const
```

Gets the current position of the read/write cursor.

### Seek

```cpp
bool Seek(nk_int64 offset, NkSeekOrigin origin = NkSeekOrigin::NK_BEGIN)
```

Moves the read/write cursor.

### SeekToBegin

```cpp
bool SeekToBegin()
```

Moves the cursor to the start of the file.

### SeekToEnd

```cpp
bool SeekToEnd()
```

Moves the cursor to the end of the file.

### GetSize

```cpp
nk_int64 GetSize() const
```

Gets the total size of the file in bytes.

### Size

```cpp
nk_int64 Size() const
```

Alias of GetSize(), shorter to write.

### Flush

```cpp
void Flush()
```

Forces the pending buffers to be written to the disk.

### GetPath

```cpp
const NkPath &GetPath() const
```

Gets the path linked to the file.

### GetMode

```cpp
NkFileMode GetMode() const
```

Gets the current open mode.

### IsEOF

```cpp
bool IsEOF() const
```

Checks whether the end of the file has been reached.

### Exists

```cpp
static bool Exists(const char *path)
```

Checks whether a file exists on the system.

### Exists

```cpp
static bool Exists(const NkPath &path)
```

Checks whether a file exists on the system (NkPath version).

### Delete

```cpp
static bool Delete(const char *path)
```

Deletes a file from the system.

### Delete

```cpp
static bool Delete(const NkPath &path)
```

Deletes a file from the system (NkPath version).

### MoveToTrash

```cpp
static bool MoveToTrash(const char *path)
```

Moves a file to the system trash (can be undone). See NkDirectory::MoveToTrash (shared implementation, handles files and directories).

### MoveToTrash

```cpp
static bool MoveToTrash(const NkPath &path)
```



### Copy

```cpp
static bool Copy(const char *source, const char *dest, bool overwrite = false)
```

Copies a file to a destination.

### Copy

```cpp
static bool Copy(const NkPath &source, const NkPath &dest, bool overwrite = false)
```

Copies a file to a destination (NkPath version).

### Move

```cpp
static bool Move(const char *source, const char *dest)
```

Moves or renames a file.

### Move

```cpp
static bool Move(const NkPath &source, const NkPath &dest)
```

Moves or renames a file (NkPath version).

### GetFileSize

```cpp
static nk_int64 GetFileSize(const char *path)
```

Gets the size of a file without opening it explicitly.

### GetFileSize

```cpp
static nk_int64 GetFileSize(const NkPath &path)
```

Gets the size of a file (NkPath version).

### ReadAllText

```cpp
static NkString ReadAllText(const char *path)
```

Reads a whole text file in a single operation.

### ReadAllText

```cpp
static NkString ReadAllText(const NkPath &path)
```

Reads a whole text file (NkPath version).

### ReadAllBytes

```cpp
static NkVector<nk_uint8> ReadAllBytes(const char *path)
```

Reads a whole binary file into a vector of bytes.

### ReadAllBytes

```cpp
static NkVector<nk_uint8> ReadAllBytes(const NkPath &path)
```

Reads a whole binary file (NkPath version).

### WriteAllText

```cpp
static bool WriteAllText(const char *path, const char *text)
```

Writes a string of text into a file (overwrites).

### WriteAllText

```cpp
static bool WriteAllText(const NkPath &path, const NkString &text)
```

Writes a string of text into a file (NkString/NkPath version).

### WriteAllBytes

```cpp
static bool WriteAllBytes(const char *path, const NkVector<nk_uint8> &data)
```

Writes a vector of bytes into a binary file (overwrites).

### WriteAllBytes

```cpp
static bool WriteAllBytes(const NkPath &path, const NkVector<nk_uint8> &data)
```

Writes a vector of bytes into a binary file (NkPath version).

### AppendAllText

```cpp
static bool AppendAllText(const char *path, const char *text)
```

Adds text AT THE END of a file (creates it if missing).

### AppendAllText

```cpp
static bool AppendAllText(const NkPath &path, const NkString &text)
```

Adds text at the end (NkPath/NkString version).

### AppendAllBytes

```cpp
static bool AppendAllBytes(const char *path, const NkVector<nk_uint8> &data)
```

Adds bytes AT THE END of a binary file (creates it if missing).

### AppendAllBytes

```cpp
static bool AppendAllBytes(const NkPath &path, const NkVector<nk_uint8> &data)
```

Adds bytes at the end (NkPath version).

### SetAndroidAssetManager

```cpp
static void SetAndroidAssetManager(void *manager)
```

Registers the global Android AAssetManager (to call once at startup by the window or activity layer). The pointer is not owned: Android manages its lifetime.

### GetAndroidAssetManager

```cpp
static void *GetAndroidAssetManager()
```

Returns the registered AAssetManager (can be nullptr).

### SetAndroidAssetSubFolder

```cpp
static void SetAndroidAssetSubFolder(const char *name)
```

Sets an application subfolder to strip, in addition to the "Resources/" prefix, when resolving Android assets. Example: for Pong, which bundles Resources/Pong/ into assets/, call SetAndroidAssetSubFolder("Pong"). The C++ path "Resources/Pong/Textures/logo.png" is tried first, then "Resources/Pong/" is stripped to give "Textures/logo.png", which matches the asset.

### SetHarmonyResourceManager

```cpp
static void SetHarmonyResourceManager(void *manager)
```

Registers the global HarmonyOS NativeResourceManager (obtained with OH_ResourceManager_InitNativeResourceManager on the NAPI side, see NkHarmonyOS.h and the NkHarmonyOnNapiInitExtra hook). Not owned.

### GetHarmonyResourceManager

```cpp
static void *GetHarmonyResourceManager()
```

Returns the registered NativeResourceManager (can be nullptr).
