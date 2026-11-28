# NKECS/Benchmark, hors service (rangé le 26/11/2026, agent ecs-std-2)

Ces deux en-têtes vivaient dans `src/NKECS/Benchmark/`. Ils sont rangés ici, sans aucune modification, parce
qu'ils ne compilent plus et que PERSONNE ne les inclut :

- Recherche du 26/11/2026 (git grep sur le superprojet et ses sous-modules, grep sur Engine/Noge, Applications/Nogee,
  Kernel/Blueprint, Jenga, Jenga-ios et les arbres arbres/nkcode170, preuve_vetements, rendu) : aucune inclusion ;
  seul `ROADMAP.md` (ligne 114) les cite.
- `NkECSStressTest.h` inclut `../Serialization/NkSerializer.h` et `../Serialization/Native/NkNativeFormat.h`, qui
  n'existent plus.
- `NkECSBenchmark.h` emploie `std::unique_ptr` et `std::make_unique` sans inclure `<memory>` : ils venaient de
  `System/NkScheduler.h`, qui n'emploie plus la bibliothèque standard depuis le lot std:: du 26/11/2026 (ecs-std).
- Les deux sont pleins de `std::` (15 et 38 emplois), contre la règle du code Nkentseu, et leurs inclusions
  relatives (`../NKECSDefines.h`) ne pointent plus nulle part depuis ce dossier.

Ils ne sont pas supprimés (règle de Rodolf : on déplace). Pour les faire revivre : les réécrire sans `std::`
(NkVector, NkUniquePtr, NKTime pour le chronomètre), les remettre sous `src/NKECS/Benchmark/`, et leur donner un
banc qui les inclut (cible de ROADMAP.md : 1M entités, 50 archétypes).
