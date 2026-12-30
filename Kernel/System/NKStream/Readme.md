# NKStream : les flux d'entrée et de sortie

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## À quoi il sert

NKStream donne une seule interface, `NkStream`, pour lire et écrire des octets à une position courante, quelle que
soit la source : un fichier, un tampon en mémoire, la console. Un code qui écrit dans un `NkStream` (un sérialiseur,
un codec d'image) écrit donc pareil dans un fichier ou en mémoire.

Le module porte aussi `NkIResource`, le contrat commun des ressources média décodées en mémoire centrale (images,
polices, sons) : chargement depuis un fichier, un tampon ou un flux, sauvegarde optionnelle.

## Ce qu'il contient (`src/NKStream/`)

| Fichier | Rôle |
|---|---|
| `NkStream.h` | L'interface `NkStream` (Open, Close, ReadRaw, WriteRaw, Seek, Tell, Size, IsEOF, encodage) et les drapeaux d'ouverture `NK_OpenMode_Read`, `NK_OpenMode_Write`, `NK_OpenMode_Append`, `NK_OpenMode_Binary`, `NK_OpenMode_Text`. |
| `NkFileStream.h` | Flux fichier au-dessus de `NkFile` (NKFileSystem), toujours en binaire ; repli sur les `assets/` de l'APK sous Android. |
| `NkBinaryStream.h` | Flux en mémoire : tampon emprunté ou possédé, qui grandit à l'écriture. |
| `NkConsoleStream.h` | Flux console (entrée, sortie, erreur standard). Attention : la classe est encore abstraite (IsEOF manque), voir son commentaire. |
| `NkIResource.h` | Contrat des ressources média CPU (NkImage, NkFont, NkAudioSample...). |
| `NkStreamExport.h` | Macros d'export (`NKSTREAM_API`). |

## Dépendances

NKCore, NKPlatform, NKLogger, NKMemory, NKContainers, NKThreading, NKFileSystem (voir `NKStream.jenga`).

## Exemple

Compilé avec les drapeaux du module, lié aux bibliothèques de `Build/Lib/Debug-Windows` et exécuté dans une `main`
(code 0 ; sortie « relu : 10 20 30 » puis « fichier écrit », et `sortie.bin` créé).

```cpp
#include "NKStream/NkBinaryStream.h"
#include "NKStream/NkFileStream.h"

using namespace nkentseu;

// En mémoire : écrire trois entiers, revenir au début, les relire.
NkBinaryStream memory(64);
const int values[3] = {10, 20, 30};
memory.Write(values, 3);
memory.Seek(0);
int read[3] = {};
memory.Read(read, 3);

// Dans un fichier : les mêmes appels.
NkFileStream file;
if (file.Open("sortie.bin", NkStream::NK_OpenMode_Write | NkStream::NK_OpenMode_Binary)) {
    file.Write(values, 3);
    file.Close();
}
```

`Read` et `Write` copient les objets octet pour octet, sans conversion de l'ordre des octets : réservés aux types
trivialement copiables, et le fichier n'est pas portable entre machines d'ordres différents.

## Fils d'exécution

Aucun flux n'est protégé : un seul fil à la fois utilise un flux donné.

## Bancs

`tests/test_smoke.cpp` (cible `NKStream_Tests`) : aller-retour en mémoire et dans un fichier.

## Pour aller plus loin

`ROADMAP.md` : ce qui est livré et ce qui reste (lecteurs typés, flux tamponné, flux compressé, encodage réel).
