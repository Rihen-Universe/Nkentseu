---
titre: Ton premier programme avec NKLogger
resume: En cinq étapes, tu crées un logger, tu écris à plusieurs niveaux, tu choisis la forme des lignes, tu écris dans un fichier et tu utilises le logger global.
ordre: 60
versions: dev
cles: tutoriel premiers pas journal log logger console fichier niveau motif
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKLogger à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : un logger et sa console

Un [[NkLogger]] reçoit les messages. Un [[NkConsoleSink]] les écrit dans la console.

{{extrait:System/NKLogger/premier_journal#creer}}

## Étape 2 : écrire à plusieurs niveaux

Chaque niveau a sa fonction : `Trace`, `Debug`, `Info`, `Warn`, `Error`, `Critical`.

{{extrait:System/NKLogger/premier_journal#ecrire}}

Les accolades numérotées sont remplacées par tes valeurs :

{{extrait:System/NKLogger/premier_journal#arguments}}

## Étape 3 : filtrer par gravité

Avec un seuil, les messages moins graves sont ignorés.

{{extrait:System/NKLogger/premier_journal#seuil}}

## Étape 4 : écrire dans un fichier

Ajoute un [[NkFileSink]], et le même logger écrit aussi dans un fichier.

{{extrait:System/NKLogger/fichiers#fichier}}

## Étape 5 : le logger global

Pour ne pas passer un logger partout, [[NkLog]] est un logger unique, atteint par la macro `logger`.

{{extrait:System/NKLogger/global_et_registre#global}}

## Et maintenant

- Lis [NKLogger : écrire le journal de ton programme](@/manuel/system/nklogger) pour les motifs, les fichiers qui tournent, le logger asynchrone et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKLogger](@/guides/exemples-nklogger).
