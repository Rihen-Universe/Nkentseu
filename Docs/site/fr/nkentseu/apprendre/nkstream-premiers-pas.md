---
titre: Ton premier programme avec NKStream
resume: En quatre étapes, tu écris des octets en mémoire, tu les relis, tu les écris dans un fichier et tu en ajoutes à la fin.
ordre: 90
versions: dev
cles: tutoriel premiers pas flux stream octets fichier mémoire
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKStream à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKStream", "NKFileSystem", "NKThreading", "NKLogger", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : écrire en mémoire

Un [[NkBinaryStream]] est un tampon qui grandit tout seul. `Write` écrit des éléments entiers.

{{extrait:System/NKStream/flux_en_memoire#ecrire}}

## Étape 2 : relire

`Seek(0)` revient au début, `Read` relit.

{{extrait:System/NKStream/flux_en_memoire#lire}}

## Étape 3 : écrire dans un fichier

Avec un [[NkFileStream]], tu ouvres, tu écris et tu fermes. Les gestes sont les mêmes qu'en mémoire.

{{extrait:System/NKStream/flux_fichier#ecrire}}

{{extrait:System/NKStream/flux_fichier#lire}}

## Étape 4 : ajouter à la fin

{{extrait:System/NKStream/flux_fichier#ajouter}}

## Et maintenant

- Lis [NKStream : lire et écrire des octets](@/manuel/system/nkstream) pour les pièges du tampon et les modes d'ouverture.
- Tous les exemples complets sont dans [Les exemples de NKStream](@/guides/exemples-nkstream).
