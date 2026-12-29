---
titre: NKSerialization : sauvegarder et charger des données et des objets
resume: Ranger des données dans une archive, les écrire en JSON, XML, YAML ou binaire, sauvegarder un objet de ta classe, et le relire.
ordre: 100
versions: dev
cles: sérialisation serialization sauvegarde charger archive json xml yaml binaire natif objet fichier réflexion
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

Un programme a besoin de garder ses données entre deux lancements : les réglages, la partie en cours, un niveau. NKSerialization transforme des données en texte ou en octets, et fait le chemin inverse.

Tout passe par une **archive**, [[NkArchive]]. C'est un arbre de valeurs, comme un dossier de fiches : chaque valeur a une clé. Une archive ne dépend d'aucun format. Tu la remplis, puis tu choisis comment l'écrire :

- **JSON**, **XML** ou **YAML** : du texte que tu peux lire et modifier à la main ;
- **binaire** et **natif** : des octets, plus compacts et plus rapides, illisibles.

Pour sauvegarder un objet de ta classe, tu as deux chemins. Ou bien tu écris toi-même les deux fonctions `Serialize` et `Deserialize` ([[NkISerializable]]). Ou bien ta classe est déjà visible par [NKReflection](@/manuel/system/nkreflection), et [[NkReflectSerializer]] fait tout le travail.

## Quand l'utiliser

- Tu veux un fichier de réglages que l'utilisateur peut éditer : une archive écrite en JSON, XML ou YAML.
- Tu veux sauvegarder une partie vite et petit : le format binaire ou natif.
- Tu veux enregistrer un objet de jeu sans écrire de code pour chaque membre : [[NkReflectSerializer]].

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKSerialization"])
```

Dans un fichier C++, inclus ce dont tu as besoin :

```cpp fragment
#include "NKSerialization/NkArchive.h"                      // NkArchive
#include "NKSerialization/JSON/NkJSONWriter.h"              // NkJSONWriter
#include "NKSerialization/JSON/NkJSONReader.h"              // NkJSONReader
#include "NKSerialization/XML/NkXMLWriter.h"                // et NkXMLReader.h
#include "NKSerialization/YAML/NkYAMLWriter.h"              // et NkYAMLReader.h
#include "NKSerialization/Binary/NkBinaryWriter.h"          // et NkBinaryReader.h
#include "NKSerialization/Native/NkNativeFormat.h"          // native::NkNativeWriter et NkNativeReader
#include "NKSerialization/NkISerializable.h"                // NkISerializable
#include "NKSerialization/NkSerializer.h"                   // Serialize, SaveToFile, LoadFromFile...
#include "NKSerialization/Reflection/NkReflectSerializer.h" // NkReflectSerializer

using namespace nkentseu;   // tous les noms de NKSerialization vivent dans nkentseu
```

## L'archive : NkArchive

Une [[NkArchive]] garde des valeurs sous des clés. Pour écrire : `SetString`, `SetBool`, `SetInt32`, `SetInt64`, `SetUInt32`, `SetUInt64`, `SetFloat32`, `SetFloat64` et `SetNull`. Pour lire : `GetString`, `GetBool`, `GetInt32`, `GetInt64`, `GetUInt32`, `GetUInt64`, `GetFloat32` et `GetFloat64`. Chaque `Get` rend `true` et remplit ta variable si la clé existe, `false` sinon. Il convertit si le type est proche (un entier peut se lire en flottant).

`Has(clé)` teste une clé, `Remove(clé)` l'enlève, `Size()` compte les clés, `Empty()` dit si elle est vide, `Clear()` la vide.

{{extrait:System/NKSerialization/archive#valeurs}}

### Les objets et les tableaux

Un objet imbriqué est une autre archive : `SetObject(clé, archive)` et `GetObject(clé, sortie)`. Un tableau de valeurs simples est un `NkVector<NkArchiveValue>`, avec `SetArray` et `GetArray`. Crée chaque valeur avec `NkArchiveValue::FromInt64`, `FromString`, `FromBool`, `FromFloat64` et leurs semblables. Pour relire, `IsInt()`, `IsFloat()`, `IsBool()`, `IsString()` disent le type de la valeur, que tu lis ensuite dans `raw.i`, `raw.f`, `raw.b` ou `text`. Un tableau d'objets passe par `SetObjectArray` et `GetObjectArray`.

{{extrait:System/NKSerialization/archive#objets}}

{{extrait:System/NKSerialization/archive#tableaux}}

### Les chemins

`SetPath("a.b.c", nœud)` descend dans les objets et crée ceux qui manquent. `GetPath("a.b.c")` rend un pointeur vers le nœud, ou `nullptr` si un maillon est absent. Un [[NkArchiveNode]] est soit une valeur simple (`IsScalar()`), soit un objet, soit un tableau.

{{extrait:System/NKSerialization/archive#chemins}}

`SetMeta` et `GetMeta` gardent de petites notes sur l'archive elle-même. `Merge(autre, écraser)` recopie les clés d'une archive dans une autre.

{{extrait:System/NKSerialization/archive#meta}}

{{exemple:System/NKSerialization/archive}}

## Écrire et lire en texte ou en octets

Chaque format a son écrivain et son lecteur, qui travaillent sur une archive.

| Format | Écrire | Lire |
|---|---|---|
| JSON | `NkJSONWriter::WriteArchive(archive, texte, joli)` | `NkJSONReader::ReadArchive(texte, archive, &erreur)` |
| XML | `NkXMLWriter::WriteArchive(archive, texte, joli)` | `NkXMLReader::ReadArchive(texte, archive, &erreur)` |
| YAML | `NkYAMLWriter::WriteArchive(archive, texte)` | `NkYAMLReader::ReadArchive(texte, archive, &erreur)` |
| binaire | `NkBinaryWriter::WriteArchive(archive, octets)` | `NkBinaryReader::ReadArchive(octets, taille, archive, &erreur)` |
| natif | `native::NkNativeWriter::WriteArchive(archive, octets)` | `native::NkNativeReader::ReadArchive(octets, taille, archive, &erreur)` |

Le texte est un `NkString`, et on lit avec `texte.View()`. Les octets sont un `NkVector<nk_uint8>` (lis avec `Data()` et `Size()`). `joli` demande une mise en page lisible. Toutes ces fonctions rendent `true` si c'est réussi. Pour la lecture, l'`erreur` est facultative : donne `nullptr` si tu ne la veux pas. Un texte cassé donne `false` et un message.

{{extrait:System/NKSerialization/formats#json}}

{{extrait:System/NKSerialization/formats#autres}}

{{extrait:System/NKSerialization/formats#binaire}}

Le format natif sait aussi compresser et ajouter une somme de contrôle (CRC32) qui détecte un fichier abîmé. La [référence de NKSerialization](@/reference/system/nkserialization) donne ses options.

{{exemple:System/NKSerialization/formats}}

## Sauvegarder un objet de ta classe

### Avec NkISerializable

Ta classe hérite de [[NkISerializable]] et écrit trois fonctions : `Serialize(archive)` remplit l'archive, `Deserialize(archive)` la relit, et `GetTypeName()` donne le nom du type, un texte qui doit vivre aussi longtemps que le programme.

{{extrait:System/NKSerialization/serialisable#classe}}

Les fonctions libres de `NkSerializer.h` font le reste. `Serialize(objet, format, texte)` écrit un objet en texte, `Deserialize(texte, format, objet)` le relit. Le format est une valeur de [[NkSerializationFormat]] : `NK_JSON`, `NK_XML`, `NK_YAML`, `NK_BINARY`, `NK_NATIVE` ou `NK_AUTO_DETECT`. Pour les formats binaires, `SerializeBinary` et `DeserializeBinary` travaillent sur des octets.

{{extrait:System/NKSerialization/serialisable#texte}}

`SaveToFile(objet, chemin)` et `LoadFromFile(chemin, objet)` écrivent et lisent un fichier. Avec `NK_AUTO_DETECT`, l'extension choisit le format : `.json`, `.xml`, `.yaml` ou `.yml`, `.bin`, `.nk` ou `.nkasset`. Une extension inconnue donne le format natif. En cas d'échec, ces fonctions rendent `false`, et le dernier argument, facultatif, reçoit le message.

{{extrait:System/NKSerialization/serialisable#fichier}}

Pour créer un objet à partir de son nom de type, inscris la classe avec `NkSerializableRegistry::Register<Type>("Nom")` ou la macro `NK_REGISTER_SERIALIZABLE(Type)` (dans un fichier `.cpp`). `CreateFromArchive(archive)` lit la clé `__type__` de l'archive, crée un objet de ce type, et le remplit. Il rend un pointeur unique vide si le type est inconnu.

> [!attention] La clé __type__ n'est pas écrite pour toi
> `Serialize(archive)` est écrit par toi, donc c'est à toi d'y mettre `archive.SetString("__type__", "Joueur")` si tu veux relire par `CreateFromArchive`.

{{extrait:System/NKSerialization/serialisable#usine}}

{{exemple:System/NKSerialization/serialisable}}

### Avec NKReflection

Si ta classe est déjà réfléchie (macros de [NKReflection](@/manuel/system/nkreflection)), tu n'écris aucune fonction. `NkReflectSerializer::SerializeObject(objet, archive)` remplit une archive avec les propriétés réfléchies, objets imbriqués et `NkVector` compris. `NkReflectSerializer::DeserializeObject(objet, archive)` fait le chemin inverse. Une propriété marquée `NK_REFLECT_TRANSIENT` n'est ni écrite ni relue.

{{extrait:System/NKSerialization/objets_reflechis#classes}}

{{extrait:System/NKSerialization/objets_reflechis#sauver}}

{{extrait:System/NKSerialization/objets_reflechis#charger}}

{{exemple:System/NKSerialization/objets_reflechis}}

## Aussi dans le module

NKSerialization contient d'autres pièces, que ce manuel ne décrit pas encore. Leur description complète est dans la [référence](@/reference/system/nkserialization) :

- les versions de données et leurs migrations (`NkSchemaVersion`, `NkSchemaMigration`) ;
- les fichiers compagnons `.nkmeta` des ressources ;
- le pont entre les fichiers d'interface `.nkgui` et l'archive.

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKSerialization](@/apprendre/nkserialization-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKSerialization](@/guides/exemples-nkserialization).
- La [référence de NKSerialization](@/reference/system/nkserialization) liste chaque type et chaque fonction, avec sa signature.
