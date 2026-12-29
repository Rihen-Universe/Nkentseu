---
titre: NKSerialization: save and load data and objects
resume: Put data in an archive, write it as JSON, XML, YAML or binary, save an object of your class, and read it back.
ordre: 100
versions: dev
cles: serialization save load archive json xml yaml binary native object file reflection
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

A program needs to keep its data between two runs: the settings, the game in progress, a level. NKSerialization turns data into text or bytes, and does the opposite.

Everything goes through an **archive**, [[NkArchive]]. It is a tree of values, like a folder of cards: each value has a key. An archive does not depend on any format. You fill it, then you choose how to write it:

- **JSON**, **XML** or **YAML**: text that you can read and edit by hand;
- **binary** and **native**: bytes, more compact and faster, not readable.

To save an object of your class, you have two ways. Either you write the two functions `Serialize` and `Deserialize` yourself ([[NkISerializable]]). Or your class is already visible to [NKReflection](@/manuel/system/nkreflection), and [[NkReflectSerializer]] does all the work.

## When to use it

- You want a settings file that the user can edit: an archive written as JSON, XML or YAML.
- You want to save a game fast and small: the binary or native format.
- You want to save a game object without writing code for each member: [[NkReflectSerializer]].

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKSerialization"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKSerialization/NkArchive.h"                      // NkArchive
#include "NKSerialization/JSON/NkJSONWriter.h"              // NkJSONWriter
#include "NKSerialization/JSON/NkJSONReader.h"              // NkJSONReader
#include "NKSerialization/XML/NkXMLWriter.h"                // and NkXMLReader.h
#include "NKSerialization/YAML/NkYAMLWriter.h"              // and NkYAMLReader.h
#include "NKSerialization/Binary/NkBinaryWriter.h"          // and NkBinaryReader.h
#include "NKSerialization/Native/NkNativeFormat.h"          // native::NkNativeWriter and NkNativeReader
#include "NKSerialization/NkISerializable.h"                // NkISerializable
#include "NKSerialization/NkSerializer.h"                   // Serialize, SaveToFile, LoadFromFile...
#include "NKSerialization/Reflection/NkReflectSerializer.h" // NkReflectSerializer

using namespace nkentseu;   // all the names of NKSerialization live in nkentseu
```

## The archive: NkArchive

A [[NkArchive]] keeps values under keys. To write: `SetString`, `SetBool`, `SetInt32`, `SetInt64`, `SetUInt32`, `SetUInt64`, `SetFloat32`, `SetFloat64` and `SetNull`. To read: `GetString`, `GetBool`, `GetInt32`, `GetInt64`, `GetUInt32`, `GetUInt64`, `GetFloat32` and `GetFloat64`. Each `Get` returns `true` and fills your variable if the key exists, `false` if not. It converts when the type is close (an integer can be read as a float).

`Has(key)` tests a key, `Remove(key)` removes it, `Size()` counts the keys, `Empty()` tells if it is empty, `Clear()` empties it.

{{extrait:System/NKSerialization/archive#valeurs}}

### Objects and arrays

A nested object is another archive: `SetObject(key, archive)` and `GetObject(key, out)`. An array of simple values is a `NkVector<NkArchiveValue>`, with `SetArray` and `GetArray`. Create each value with `NkArchiveValue::FromInt64`, `FromString`, `FromBool`, `FromFloat64` and the like. To read back, `IsInt()`, `IsFloat()`, `IsBool()`, `IsString()` tell the type of the value, which you then read in `raw.i`, `raw.f`, `raw.b` or `text`. An array of objects goes through `SetObjectArray` and `GetObjectArray`.

{{extrait:System/NKSerialization/archive#objets}}

{{extrait:System/NKSerialization/archive#tableaux}}

### Paths

`SetPath("a.b.c", node)` goes down into the objects and creates the ones that are missing. `GetPath("a.b.c")` returns a pointer to the node, or `nullptr` if a link is missing. A [[NkArchiveNode]] is either a simple value (`IsScalar()`), an object, or an array.

{{extrait:System/NKSerialization/archive#chemins}}

`SetMeta` and `GetMeta` keep small notes about the archive itself. `Merge(other, overwrite)` copies the keys of an archive into another.

{{extrait:System/NKSerialization/archive#meta}}

{{exemple:System/NKSerialization/archive}}

## Write and read as text or bytes

Each format has its writer and its reader, which work on an archive.

| Format | Write | Read |
|---|---|---|
| JSON | `NkJSONWriter::WriteArchive(archive, text, pretty)` | `NkJSONReader::ReadArchive(text, archive, &error)` |
| XML | `NkXMLWriter::WriteArchive(archive, text, pretty)` | `NkXMLReader::ReadArchive(text, archive, &error)` |
| YAML | `NkYAMLWriter::WriteArchive(archive, text)` | `NkYAMLReader::ReadArchive(text, archive, &error)` |
| binary | `NkBinaryWriter::WriteArchive(archive, bytes)` | `NkBinaryReader::ReadArchive(bytes, size, archive, &error)` |
| native | `native::NkNativeWriter::WriteArchive(archive, bytes)` | `native::NkNativeReader::ReadArchive(bytes, size, archive, &error)` |

The text is a `NkString`, and you read with `text.View()`. The bytes are a `NkVector<nk_uint8>` (read with `Data()` and `Size()`). `pretty` asks for a readable layout. All these functions return `true` if they worked. For reading, the `error` is optional: give `nullptr` if you do not want it. A broken text gives `false` and a message.

{{extrait:System/NKSerialization/formats#json}}

{{extrait:System/NKSerialization/formats#autres}}

{{extrait:System/NKSerialization/formats#binaire}}

The native format can also compress and add a checksum (CRC32) that detects a damaged file. The [NKSerialization reference](@/reference/system/nkserialization) gives its options.

{{exemple:System/NKSerialization/formats}}

## Saving an object of your class

### With NkISerializable

Your class inherits from [[NkISerializable]] and writes three functions: `Serialize(archive)` fills the archive, `Deserialize(archive)` reads it back, and `GetTypeName()` gives the name of the type, a text that must live as long as the program.

{{extrait:System/NKSerialization/serialisable#classe}}

The free functions of `NkSerializer.h` do the rest. `Serialize(object, format, text)` writes an object as text, `Deserialize(text, format, object)` reads it back. The format is a value of [[NkSerializationFormat]]: `NK_JSON`, `NK_XML`, `NK_YAML`, `NK_BINARY`, `NK_NATIVE` or `NK_AUTO_DETECT`. For binary formats, `SerializeBinary` and `DeserializeBinary` work on bytes.

{{extrait:System/NKSerialization/serialisable#texte}}

`SaveToFile(object, path)` and `LoadFromFile(path, object)` write and read a file. With `NK_AUTO_DETECT`, the extension chooses the format: `.json`, `.xml`, `.yaml` or `.yml`, `.bin`, `.nk` or `.nkasset`. An unknown extension gives the native format. On failure, these functions return `false`, and the last argument, which is optional, receives the message.

{{extrait:System/NKSerialization/serialisable#fichier}}

To create an object from the name of its type, register the class with `NkSerializableRegistry::Register<Type>("Name")` or the macro `NK_REGISTER_SERIALIZABLE(Type)` (in a `.cpp` file). `CreateFromArchive(archive)` reads the key `__type__` of the archive, creates an object of this type, and fills it. It returns an empty unique pointer if the type is unknown.

> [!attention] The __type__ key is not written for you
> `Serialize(archive)` is written by you, so it is up to you to put `archive.SetString("__type__", "Joueur")` in it if you want to read back with `CreateFromArchive`.

{{extrait:System/NKSerialization/serialisable#usine}}

{{exemple:System/NKSerialization/serialisable}}

### With NKReflection

If your class is already reflected (macros of [NKReflection](@/manuel/system/nkreflection)), you write no function. `NkReflectSerializer::SerializeObject(object, archive)` fills an archive with the reflected properties, nested objects and `NkVector` included. `NkReflectSerializer::DeserializeObject(object, archive)` does the opposite. A property marked `NK_REFLECT_TRANSIENT` is neither written nor read.

{{extrait:System/NKSerialization/objets_reflechis#classes}}

{{extrait:System/NKSerialization/objets_reflechis#sauver}}

{{extrait:System/NKSerialization/objets_reflechis#charger}}

{{exemple:System/NKSerialization/objets_reflechis}}

## Also in the module

NKSerialization has other parts, which this manual does not describe yet. Their full description is in the [reference](@/reference/system/nkserialization):

- data versions and their migrations (`NkSchemaVersion`, `NkSchemaMigration`);
- the `.nkmeta` companion files of resources;
- the bridge between the `.nkgui` interface files and the archive.

## To go further

- The tutorial [Your first program with NKSerialization](@/apprendre/nkserialization-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKSerialization examples](@/guides/exemples-nkserialization).
- The [NKSerialization reference](@/reference/system/nkserialization) lists every type and every function, with its signature.
