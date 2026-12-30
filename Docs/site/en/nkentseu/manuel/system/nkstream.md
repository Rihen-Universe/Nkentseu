---
titre: NKStream: read and write bytes, in memory or in a file
resume: One same way to read and write bytes, whether they are in a memory buffer or in a file: open, write, move, read back.
ordre: 90
versions: dev
cles: stream bytes binary file memory read write seek buffer encoding
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

A **stream** is a row of bytes that you read or write, one piece after the other. NKStream gives one single way for all streams. Whether the bytes are in memory or in a file, you write `Write`, `Read` and `Seek` the same way.

NKStream has three streams:

- [[NkBinaryStream]]: a buffer of bytes in memory, which grows by itself.
- [[NkFileStream]]: a file on the disk.
- [[NkConsoleStream]]: the input and the output of the console (see below: it has a known problem).

All three inherit from [[NkStream]]. A function that takes a `NkStream&` works with any of them: it does not know, and does not need to know, where the bytes go.

## When to use it

- You want to prepare bytes in memory (a network packet, a file to write in one go): [[NkBinaryStream]].
- You want to read or write a binary file, by pieces, with moves: [[NkFileStream]].
- You write a loading function that must work from a file as well as from memory: take a `NkStream&`.

If you only want to read or write a text file in one go, [NKFileSystem](@/manuel/system/nkfilesystem) is simpler: `NkFile::ReadAllText` and `NkFile::WriteAllText`.

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKStream"])
```

In a C++ file:

```cpp fragment
#include "NKStream/NkBinaryStream.h"   // NkBinaryStream
#include "NKStream/NkFileStream.h"     // NkFileStream
#include "NKStream/NkConsoleStream.h"  // NkConsoleStream

using namespace nkentseu;   // all the names of NKStream live in nkentseu
```

## The common way: NkStream

These functions exist on all streams.

| Function | What it does |
|---|---|
| `Open(path, mode)` | opens the stream. Returns `true` if it worked |
| `Close()` | closes the stream |
| `IsOpen()` | tells if the stream is open |
| `Write(data, count)` | writes `count` elements, returns the number of elements written |
| `Read(buffer, count)` | reads up to `count` elements, returns the number of elements read |
| `WriteRaw(data, bytes)` and `ReadRaw(buffer, bytes)` | the same, counting bytes |
| `Seek(position)` | goes to a byte. Returns `false` if it is not possible |
| `Tell()` | gives the current position |
| `Size()` | gives the total size in bytes |
| `IsEOF()` | tells if you are at the end |

`Write` and `Read` count in **elements**: `Write(values, 3)` writes three `int32`, so twelve bytes. `WriteRaw` and `ReadRaw` count in **bytes**. All of them return what was really done: if you get less than you asked for, there was not enough room or not enough bytes.

For `Open`, the mode is a mix of these `NkStream` values: `NK_OpenMode_Read`, `NK_OpenMode_Write`, `NK_OpenMode_Append`, `NK_OpenMode_Binary` and `NK_OpenMode_Text`. You combine them with `|`.

## In memory: NkBinaryStream

To create a stream that owns its buffer, give it a capacity: `NkBinaryStream stream(static_cast<usize>(64));`. The `static_cast<usize>` matters: without it, a number like `64` does not always choose the right form of constructor (see below).

At the start, the size is zero, even if the capacity is 64. The size grows when you write. The position moves forward at each write and each read.

{{extrait:System/NKStream/flux_en_memoire#ecrire}}

To read back, go to the start with `Seek(0)`. `IsEOF()` tells if you have read everything. Reading more than what is left does not crash: you get what is left. And `Seek` refuses a position after the end of the data.

{{extrait:System/NKStream/flux_en_memoire#lire}}

If you write more than the capacity, the buffer grows by itself. `Data()` gives a pointer to the bytes, to read them or to send them elsewhere (for example on the network).

{{extrait:System/NKStream/flux_en_memoire#grandir}}

To overwrite a piece, move with `Seek` then write. `Resize(n)` sets the size, and `Reserve(n)` prepares room without changing the size.

> [!attention] Resize does not fill the added bytes
> If you make a stream bigger with `Resize`, the new bytes are not set to zero. Write them before you read them.

{{extrait:System/NKStream/flux_en_memoire#ecraser}}

> [!attention] A buffer that you give is quickly left behind
> You can create a stream on your own buffer: `NkBinaryStream stream(buffer, capacity)`. The stream does not own this buffer, and its start size is zero, so it does not read back what you put in it (call `Resize` to say how many bytes are already there). As soon as you write more than the capacity, the stream allocates a new buffer, copies into it, and no longer uses yours: your buffer receives nothing more. Give a capacity that is big enough, or prefer a stream that owns its buffer.

> [!attention] A zero is ambiguous
> `NkBinaryStream stream(0)` does not compile: `0` can be a null pointer or a capacity. Write `NkBinaryStream stream(static_cast<usize>(0))` or `NkBinaryStream stream;`.

> [!attention] Do not copy a NkBinaryStream
> The class does not forbid copying, but it owns a buffer: two copies would each free it. Pass it by reference.

{{exemple:System/NKStream/flux_en_memoire}}

## In a file: NkFileStream

[[NkFileStream]] is built on [NKFileSystem](@/manuel/system/nkfilesystem). The file is always opened in binary: no conversion of line ends.

- `NK_OpenMode_Write` creates the file, or empties it if it exists.
- `NK_OpenMode_Read` opens an existing file. If it does not exist, `Open` returns `false`.
- `NK_OpenMode_Write | NK_OpenMode_Append` writes at the end, without erasing.
- `NK_OpenMode_Read | NK_OpenMode_Write` reads and writes.

The destructor closes the file, but call `Close()` yourself when you are done: it is clearer.

{{extrait:System/NKStream/flux_fichier#ecrire}}

{{extrait:System/NKStream/flux_fichier#lire}}

{{extrait:System/NKStream/flux_fichier#ajouter}}

{{extrait:System/NKStream/flux_fichier#echec}}

`GetFile()` gives the [[NkFile]] hidden below, if you need one of its functions.

> [!attention] Flush does nothing
> `NkFileStream::Flush()` exists but does nothing for now. To be sure that everything is written, call `Close()`.

{{exemple:System/NKStream/flux_fichier}}

## The console: NkConsoleStream

> [!attention] Known problem: NkConsoleStream cannot be built
> [[NkConsoleStream]] should give the input and the output of the console, but it does not define `IsEOF()`, which [[NkStream]] requires. The compiler sees it as an abstract class, and `NkConsoleStream out(NkConsoleStream::NK_StreamType_Output);` does not compile. Until it is fixed, write to the console with `NkPrintln`. The other streams are not affected.

## Encoding

`SetEncoding(NkEncoding::NK_Encoding_UTF8)` asks the stream to write the byte order mark (BOM) at the head of a file opened for writing, on Windows. `NkEncoding::NK_Encoding_UTF16_LE` does the same for UTF-16. The values are `NK_Encoding_System_Default`, `NK_Encoding_UTF8`, `NK_Encoding_UTF16_LE` and `NK_Encoding_UTF16_BE`. `GetEncoding()` returns the chosen value. On Windows, `SetEncoding` returns `false` for any other value.

## To go further

- The tutorial [Your first program with NKStream](@/apprendre/nkstream-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKStream examples](@/guides/exemples-nkstream).
- The [NKStream reference](@/reference/system/nkstream) lists every type and every function, with its signature.
