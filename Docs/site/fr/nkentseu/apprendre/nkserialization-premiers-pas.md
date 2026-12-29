---
titre: Ton premier programme avec NKSerialization
resume: En quatre étapes, tu remplis une archive, tu l'écris en JSON, tu sauvegardes un objet de ta classe et tu le recharges depuis un fichier.
ordre: 100
versions: dev
cles: tutoriel premiers pas sérialisation archive json objet fichier
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKSerialization à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKSerialization", "NKReflection", "NKFileSystem", "NKThreading", "NKLogger", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : remplir une archive

{{extrait:System/NKSerialization/archive#valeurs}}

## Étape 2 : l'écrire en JSON et la relire

{{extrait:System/NKSerialization/formats#json}}

## Étape 3 : sauvegarder un objet de ta classe

{{extrait:System/NKSerialization/serialisable#classe}}

{{extrait:System/NKSerialization/serialisable#texte}}

## Étape 4 : dans un fichier

{{extrait:System/NKSerialization/serialisable#fichier}}

## Et maintenant

- Lis [NKSerialization : sauvegarder et charger des données et des objets](@/manuel/system/nkserialization) pour les autres formats et pour les classes réfléchies.
- Tous les exemples complets sont dans [Les exemples de NKSerialization](@/guides/exemples-nkserialization).
