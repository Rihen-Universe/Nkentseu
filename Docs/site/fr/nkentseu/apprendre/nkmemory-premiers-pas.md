---
titre: Ton premier programme avec NKMemory
resume: En cinq étapes, tu laisses un pointeur libérer ta mémoire, tu partages un objet, tu choisis un allocateur, tu copies des octets et tu comptes la mémoire utilisée.
ordre: 30
versions: dev
cles: tutoriel premiers pas memoire pointeur unique partage allocateur
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKMemory à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : un pointeur qui libère tout seul

Voici une classe qui dit quand elle est créée et quand elle est détruite :

{{extrait:Foundation/NKMemory/pointeurs_uniques#classe}}

Avec un [[NkUniquePtr]], elle est détruite à la fin du bloc. Tu n'écris jamais `delete`.

{{extrait:Foundation/NKMemory/pointeurs_uniques#portee}}

## Étape 2 : donner l'objet à quelqu'un d'autre

Un [[NkUniquePtr]] ne se copie pas : il se déplace.

{{extrait:Foundation/NKMemory/pointeurs_uniques#deplacer}}

## Étape 3 : partager un objet

Quand plusieurs parties du programme se servent du même objet, prends un [[NkSharedPtr]]. L'objet est détruit quand le dernier propriétaire part.

{{extrait:Foundation/NKMemory/pointeurs_partages#partage}}

## Étape 4 : choisir un allocateur

Un [[NkLinearAllocator]] donne de la mémoire à la suite, et la rend tout d'un coup avec `Reset()`.

{{extrait:Foundation/NKMemory/allocateurs#lineaire}}

> [!attention] Teste le résultat
> Quand la place manque, `Allocate` rend `nullptr`.

{{extrait:Foundation/NKMemory/allocateurs#plein}}

## Étape 5 : compter la mémoire

{{extrait:Foundation/NKMemory/suivi_memoire#compter}}

{{extrait:Foundation/NKMemory/suivi_memoire#rendre}}

## Et maintenant

- Lis [NKMemory : la mémoire, ses propriétaires et ses allocateurs](@/manuel/foundation/nkmemory) pour les pools, les arènes, les fonctions sur les octets et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKMemory](@/guides/exemples-nkmemory).
