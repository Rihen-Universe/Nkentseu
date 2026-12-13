---
titre: Ton premier programme avec NKContainers
resume: En six étapes, tu ranges des nombres dans un vecteur, tu cherches par nom dans une table, tu retires les doublons, tu traites des files, tu manipules du texte et tu mets en forme ce que tu écris.
ordre: 40
versions: dev
cles: tutoriel premiers pas conteneur vecteur table ensemble pile file chaine format
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKContainers à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKContainers", "NKMemory", "NKCore", "NKPlatform"])
```

## Étape 1 : un vecteur

Un [[NkVector]] est une liste de valeurs qui grandit quand tu ajoutes. `PushBack` ajoute à la fin.

{{extrait:Foundation/NKContainers/vecteur#creer}}

Lis un élément avec `[numéro]` (le premier a le numéro 0), ou avec `At(numéro)` qui vérifie le numéro.

{{extrait:Foundation/NKContainers/vecteur#lire}}

## Étape 2 : insérer, retirer, chercher

{{extrait:Foundation/NKContainers/vecteur#modifier}}

{{extrait:Foundation/NKContainers/vecteur#chercher}}

## Étape 3 : chercher par nom avec une table

Une [[NkHashMap]] associe une clé (ici un nom) à une valeur (ici un score).

{{extrait:Foundation/NKContainers/tables#hachage}}

Quand tu n'es pas sûr que la clé existe, `Find` rend un pointeur, ou `nullptr` si elle manque.

{{extrait:Foundation/NKContainers/tables#chercher}}

## Étape 4 : retirer les doublons avec un ensemble

Un [[NkSet]] refuse une valeur qu'il a déjà, et se parcourt dans l'ordre croissant.

{{extrait:Foundation/NKContainers/ensembles#ensemble}}

{{extrait:Foundation/NKContainers/ensembles#parcours}}

## Étape 5 : une file et une pile

Une file sert dans l'ordre d'arrivée. Une pile sert dans l'ordre inverse.

{{extrait:Foundation/NKContainers/adaptateurs#file}}

{{extrait:Foundation/NKContainers/adaptateurs#pile}}

## Étape 6 : du texte

Une [[NkString]] se colle avec `+`, se cherche avec `Contains` et `Find`, et se met en forme avec `NkFormat`.

{{extrait:Foundation/NKContainers/chaines#creer}}

{{extrait:Foundation/NKContainers/chaines#chercher}}

{{extrait:Foundation/NKContainers/formatage#simple}}

## Et maintenant

- Lis [NKContainers : les conteneurs, les chaînes et l'affichage](@/manuel/foundation/nkcontainers) pour les listes, l'anneau, les paires, les tuples et les pièges.
- Tous les exemples complets sont dans [Les exemples de NKContainers](@/guides/exemples-nkcontainers).
