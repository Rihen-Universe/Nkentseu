---
titre: NKStream : lire et écrire des octets, en mémoire ou dans un fichier
resume: Un même geste pour lire et écrire des octets, que ce soit dans un tampon en mémoire ou dans un fichier : ouvrir, écrire, se déplacer, relire.
ordre: 90
versions: dev
cles: flux stream octets binaire fichier mémoire lecture écriture seek tampon encodage
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## À quoi il sert

Un **flux** est une suite d'octets que tu lis ou que tu écris, un morceau après l'autre. NKStream donne un seul geste pour tous les flux. Que les octets soient dans la mémoire ou dans un fichier, tu écris `Write`, `Read` et `Seek` de la même façon.

NKStream contient trois flux :

- [[NkBinaryStream]] : un tampon d'octets en mémoire, qui grandit tout seul.
- [[NkFileStream]] : un fichier sur le disque.
- [[NkConsoleStream]] : l'entrée et la sortie de la console (voir plus bas : il a un problème connu).

Tous les trois héritent de [[NkStream]]. Une fonction qui prend un `NkStream&` marche donc avec n'importe lequel : elle ne sait pas, et n'a pas besoin de savoir, où vont les octets.

## Quand l'utiliser

- Tu veux préparer des octets en mémoire (un paquet réseau, un fichier à écrire d'un coup) : [[NkBinaryStream]].
- Tu veux lire ou écrire un fichier binaire, par morceaux, avec des déplacements : [[NkFileStream]].
- Tu écris une fonction de chargement qui doit marcher depuis un fichier comme depuis la mémoire : prends un `NkStream&`.

Si tu veux seulement lire ou écrire un fichier texte en une fois, [NKFileSystem](@/manuel/system/nkfilesystem) est plus simple : `NkFile::ReadAllText` et `NkFile::WriteAllText`.

Pour le lier, une ligne dans ton `.jenga` :

```jenga
nkentseudependson(["NKStream"])
```

Dans un fichier C++ :

```cpp fragment
#include "NKStream/NkBinaryStream.h"   // NkBinaryStream
#include "NKStream/NkFileStream.h"     // NkFileStream
#include "NKStream/NkConsoleStream.h"  // NkConsoleStream

using namespace nkentseu;   // tous les noms de NKStream vivent dans nkentseu
```

## Le geste commun : NkStream

Ces fonctions existent sur tous les flux.

| Fonction | Ce qu'elle fait |
|---|---|
| `Open(chemin, mode)` | ouvre le flux. Rend `true` si c'est réussi |
| `Close()` | ferme le flux |
| `IsOpen()` | dit si le flux est ouvert |
| `Write(données, nombre)` | écrit `nombre` éléments, rend le nombre d'éléments écrits |
| `Read(tampon, nombre)` | lit jusqu'à `nombre` éléments, rend le nombre d'éléments lus |
| `WriteRaw(données, octets)` et `ReadRaw(tampon, octets)` | la même chose, en comptant des octets |
| `Seek(position)` | se place à un octet. Rend `false` si ce n'est pas possible |
| `Tell()` | donne la position courante |
| `Size()` | donne la taille totale en octets |
| `IsEOF()` | dit si on est à la fin |

`Write` et `Read` comptent en **éléments** : `Write(valeurs, 3)` écrit trois `int32`, donc douze octets. `WriteRaw` et `ReadRaw` comptent en **octets**. Toutes rendent ce qui a vraiment été fait : si on te rend moins que demandé, c'est qu'il n'y avait plus assez de place ou d'octets.

Pour `Open`, le mode est une combinaison de ces valeurs de `NkStream` : `NK_OpenMode_Read`, `NK_OpenMode_Write`, `NK_OpenMode_Append`, `NK_OpenMode_Binary` et `NK_OpenMode_Text`. On les combine avec `|`.

## En mémoire : NkBinaryStream

Pour créer un flux qui possède son tampon, donne-lui une capacité : `NkBinaryStream flux(static_cast<usize>(64));`. Le `static_cast<usize>` compte : sans lui, un nombre comme `64` ne choisit pas toujours la bonne forme de constructeur (voir plus bas).

Au départ, la taille est zéro, même si la capacité est 64. La taille augmente quand tu écris. La position avance à chaque écriture et à chaque lecture.

{{extrait:System/NKStream/flux_en_memoire#ecrire}}

Pour relire, reviens au début avec `Seek(0)`. `IsEOF()` dit si tu as tout lu. Lire plus que ce qui reste ne plante pas : tu reçois ce qui reste. Et `Seek` refuse une position après la fin des données.

{{extrait:System/NKStream/flux_en_memoire#lire}}

Si tu écris plus que la capacité, le tampon grandit tout seul. `Data()` donne un pointeur vers les octets, pour les lire ou les envoyer ailleurs (par exemple sur le réseau).

{{extrait:System/NKStream/flux_en_memoire#grandir}}

Pour écraser un morceau, place-toi avec `Seek` puis écris. `Resize(n)` fixe la taille, et `Reserve(n)` prépare de la place sans changer la taille.

> [!attention] Resize ne remplit pas les octets ajoutés
> Si tu agrandis un flux avec `Resize`, les nouveaux octets ne sont pas mis à zéro. Écris-les avant de les lire.

{{extrait:System/NKStream/flux_en_memoire#ecraser}}

> [!attention] Un tampon que tu donnes est vite abandonné
> Tu peux créer un flux sur un tampon à toi : `NkBinaryStream flux(tampon, capacité)`. Le flux ne possède pas ce tampon, et sa taille de départ est zéro, donc il ne relit pas ce que tu y as mis (appelle `Resize` pour dire combien d'octets sont déjà là). Dès que tu écris plus que la capacité, le flux alloue un nouveau tampon, copie dedans, et n'utilise plus le tien : ton tampon ne reçoit plus rien. Donne une capacité assez grande, ou préfère un flux qui possède son tampon.

> [!attention] Un nombre zéro est ambigu
> `NkBinaryStream flux(0)` ne compile pas : `0` peut être un pointeur nul ou une capacité. Écris `NkBinaryStream flux(static_cast<usize>(0))` ou `NkBinaryStream flux;`.

> [!attention] Ne copie pas un NkBinaryStream
> La classe n'interdit pas la copie, mais elle possède un tampon : deux copies le libéreraient chacune. Passe-la par référence.

{{exemple:System/NKStream/flux_en_memoire}}

## Dans un fichier : NkFileStream

[[NkFileStream]] s'appuie sur [NKFileSystem](@/manuel/system/nkfilesystem). Le fichier est toujours ouvert en binaire : aucune conversion de fin de ligne.

- `NK_OpenMode_Write` crée le fichier, ou le vide s'il existe.
- `NK_OpenMode_Read` ouvre un fichier existant. S'il n'existe pas, `Open` rend `false`.
- `NK_OpenMode_Write | NK_OpenMode_Append` écrit à la fin, sans effacer.
- `NK_OpenMode_Read | NK_OpenMode_Write` lit et écrit.

Le destructeur ferme le fichier, mais appelle `Close()` toi-même quand tu as fini : c'est plus clair.

{{extrait:System/NKStream/flux_fichier#ecrire}}

{{extrait:System/NKStream/flux_fichier#lire}}

{{extrait:System/NKStream/flux_fichier#ajouter}}

{{extrait:System/NKStream/flux_fichier#echec}}

`GetFile()` donne le [[NkFile]] qui se cache dessous, si tu as besoin d'une de ses fonctions.

> [!attention] Flush ne fait rien
> `NkFileStream::Flush()` existe mais ne fait rien pour l'instant. Pour être sûr que tout est écrit, appelle `Close()`.

{{exemple:System/NKStream/flux_fichier}}

## La console : NkConsoleStream

> [!attention] Problème connu : NkConsoleStream ne se construit pas
> [[NkConsoleStream]] devrait donner l'entrée et la sortie de la console, mais il ne définit pas `IsEOF()`, que [[NkStream]] exige. Le compilateur le voit comme une classe abstraite, et `NkConsoleStream sortie(NkConsoleStream::NK_StreamType_Output);` ne compile pas. En attendant la correction, écris dans la console avec `NkPrintln`. Les autres flux ne sont pas touchés.

## L'encodage

`SetEncoding(NkEncoding::NK_Encoding_UTF8)` demande au flux d'écrire la marque d'ordre des octets (BOM) en tête d'un fichier ouvert en écriture, sous Windows. `NkEncoding::NK_Encoding_UTF16_LE` fait de même pour l'UTF-16. Les valeurs sont `NK_Encoding_System_Default`, `NK_Encoding_UTF8`, `NK_Encoding_UTF16_LE` et `NK_Encoding_UTF16_BE`. `GetEncoding()` rend la valeur choisie. Sous Windows, `SetEncoding` rend `false` pour une autre valeur.

## Pour aller plus loin

- Le tutoriel [Ton premier programme avec NKStream](@/apprendre/nkstream-premiers-pas) construit des programmes pas à pas.
- Tous les exemples complets sont dans [Les exemples de NKStream](@/guides/exemples-nkstream).
- La [référence de NKStream](@/reference/system/nkstream) liste chaque type et chaque fonction, avec sa signature.
