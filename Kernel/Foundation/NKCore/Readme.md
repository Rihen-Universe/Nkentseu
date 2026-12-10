# NKCore

> ✅ **Livré et stable** (état vérifié le 11/12/2026 d'après `src/NKCore/`). Ce fichier était vide ; il est écrit
> d'après le code. L'état détaillé de chaque brique est dans la [ROADMAP](ROADMAP.md).

NKCore est le **socle de types et d'utilitaires bas niveau** de Nkentseu : tout le reste (NKMath, NKMemory,
NKContainers, NKRHI, NKRenderer…) s'appuie dessus. Il n'utilise pas la bibliothèque standard.

## Ce qu'il fournit (`src/NKCore/`)

| Brique | Fichiers |
|---|---|
| Types fondamentaux | `NkTypes.h`, `NkLimits.h/.cpp`, `NkVersion.h` |
| Macros, configuration, export | `NkMacros.h`, `NkConfig.h`, `NkCoreApi.h`, `NkCoreExport.h`, `NkExport.h`, `NkBuiltin.h` |
| Traits et utilitaires de types | `NkTraits.h/.cpp`, `NkTypeUtils.h` |
| Assertions | `Assert/` |
| Bits et atomiques | `NkBits.h/.cpp`, `NkAtomic.h` |
| Valeurs et appels | `NkOptional.h`, `NkVariant.h`, `NkInvoke.h`, `NkEnumeration.h` (partiel) |
| Détection de la plateforme à l'exécution | `NkPlatform.h/.cpp` |
| Texte de base | `Text/` |

Point d'entrée : `NKCore/NKCore.h`.

## Construction et tests

- Module décrit dans `NKCore.jenga`.
- Essais : `tests/test_smoke.cpp`, `tests/benchmark_smoke.cpp` ; banc de sortie : `bancs/banc_sortie.sh`.

## Ce qui reste

Voir la [ROADMAP](ROADMAP.md) : l'énumération est partielle, la couverture de tests aussi, et la documentation
publique consolidée reste à écrire.

Mis à jour le 11/12/2026 d'après le code.
