---
titre: Ton premier programme avec NKFileSystem
resume: En cinq étapes, tu construis un chemin, tu écris et tu lis un fichier, tu parcours un dossier et tu es prévenu d'un changement.
ordre: 80
versions: dev
cles: tutoriel premiers pas fichier dossier chemin lecture écriture surveillance
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKFileSystem à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKFileSystem", "NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : un chemin

Un [[NkPath]] découpe un chemin sans toucher au disque.

{{extrait:System/NKFileSystem/chemins#decouper}}

## Étape 2 : assembler un chemin

Le signe `/` ajoute un morceau.

{{extrait:System/NKFileSystem/chemins#assembler}}

## Étape 3 : écrire et lire un fichier

[[NkFile]] écrit et lit un texte en un seul appel.

{{extrait:System/NKFileSystem/fichiers#tout_d_un_coup}}

## Étape 4 : parcourir un dossier

[[NkDirectory]] crée, liste et efface des dossiers.

{{extrait:System/NKFileSystem/dossiers#creer}}

{{extrait:System/NKFileSystem/dossiers#lister}}

## Étape 5 : être prévenu d'un changement

Un [[NkFileWatcher]] appelle ton code quand un fichier change.

{{extrait:System/NKFileSystem/surveillance#surveiller}}

## Et maintenant

- Lis [NKFileSystem : chemins, fichiers et dossiers](@/manuel/system/nkfilesystem) pour les octets, la copie, les attributs et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKFileSystem](@/guides/exemples-nkfilesystem).
