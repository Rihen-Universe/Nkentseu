---
titre: Ton premier programme avec NKTime
resume: En cinq étapes, tu mesures un temps, tu dis une durée, tu cadences une boucle de jeu, tu lis la date et tu changes de fuseau.
ordre: 70
versions: dev
cles: tutoriel premiers pas temps chrono durée date heure fuseau horloge
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout le code de ce tutoriel est réel : ce sont des programmes de `Docs/exemples/`, compilés et exécutés à chaque construction de cette documentation. Ce que tu lis sous « Sortie » est ce qu'ils ont affiché.

Ton `.jenga` ressemble à celui du [tutoriel de NKCore](@/apprendre/nkcore-premiers-pas). Il ajoute NKTime à la liste :

```jenga
with project("MonPremierProgramme"):
    consoleapp()
    language("C++")
    cppdialect("C++20")
    files(["main.cpp"])
    nkentseudependson(["NKTime", "NKLogger", "NKThreading", "NKMemory", "NKCore", "NKPlatform", "NKContainers"])
```

## Étape 1 : mesurer un temps

Un [[NkChrono]] démarre quand tu le construis. `Elapsed()` rend le temps écoulé.

{{extrait:System/NKTime/chronometre#mesurer}}

## Étape 2 : lire le résultat dans l'unité que tu veux

Le résultat est un [[NkElapsedTime]]. Il garde la même durée en nanosecondes, microsecondes, millisecondes et secondes.

{{extrait:System/NKTime/chronometre#unites}}

## Étape 3 : dire une durée

Une [[NkDuration]] sert à dire une durée ou à calculer avec elle. Écris les entiers avec `LL`.

{{extrait:System/NKTime/durees#creer}}

{{extrait:System/NKTime/durees#calcul}}

## Étape 4 : cadencer une boucle de jeu

[[NkClock]] donne la durée de chaque image avec `Tick()`, et sait mettre en pause ou ralentir.

{{extrait:System/NKTime/horloge_de_jeu#tick}}

{{extrait:System/NKTime/horloge_de_jeu#pause}}

## Étape 5 : la date, l'heure et le fuseau

[[NkDate]] est un jour, [[NkTime]] une heure du jour, [[NkTimeZone]] passe d'un fuseau à l'autre.

{{extrait:System/NKTime/dates_et_heures#date}}

{{extrait:System/NKTime/fuseaux_et_horloge_murale#convertir}}

## Et maintenant

- Lis [NKTime : mesurer le temps, dire une durée, lire la date](@/manuel/system/nktime) pour les écarts, les pièges de l'attente et l'horloge du calendrier.
- Tous les exemples complets sont dans [Les exemples de NKTime](@/guides/exemples-nktime).
