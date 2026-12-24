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

## Dépendances

- **NKPlatform** seulement (détection de la plateforme et du compilateur à la compilation) ; C++20, aucune
  bibliothèque standard.
- Android : la bibliothèque système `log` (logcat) ; HarmonyOS : `hilog_ndk.z`. Ailleurs, rien.

## Exemple

```cpp
#include "NKCore/NkTypes.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/Text/NkOutput.h"

using namespace nkentseu;

NkAtomic<uint64> gFrames(0); // compteur partagé entre fils

void OnFrame() {
    const uint64 n = gFrames.FetchAdd(1) + 1; // FetchAdd rend l'ancienne valeur

    // Équivalent de printf, sans libc : tamponné, vidé selon la destination.
    NkPrintfOutput("image %llu\n", (unsigned long long)n);

    // Équivalent de fprintf(stderr, ...) : jamais retenu.
    if (n % 1000 == 0)
        NkFprintf(NkStdStream::NK_StdStream_Error, "%llu images\n", (unsigned long long)n);
}
```

## Noms en anglais (24/12/2026)

Les noms français de `Text/NkOutput.h` et `NkSignalInterface.h` sont passés en anglais (par exemple `NkFlux` ->
`NkStdStream`, `NkPrintfSortie` -> `NkPrintfOutput`, `NkSignalerInterface` -> `NkNotifyInterface`). La table complète
est `Tools/EnglishNaming/rename_table.tsv` ; l'outil `Tools/EnglishNaming/nk_rename.py` la rejoue sur tout code écrit
avec les anciens noms. Les fichiers aussi : la sortie standard s'appelle `Text/NkOutput.h` et `Text/NkOutput.cpp`
(table `Tools/EnglishNaming/file_table.tsv`, rejouée par `nk_rename_files.py`) ; l'ancien nom d'en-tête reste un
simple renvoi vers `NkOutput.h`, le temps que tous les appelants l'aient quitté.

## Construction et tests

- Module décrit dans `NKCore.jenga`.
- Essais : `tests/test_smoke.cpp`, `tests/benchmark_smoke.cpp` ; banc de sortie : `bancs/banc_sortie.sh`.

## Ce qui reste

Voir la [ROADMAP](ROADMAP.md) : l'énumération est partielle, la couverture de tests aussi, et la documentation
publique consolidée reste à écrire.

Mis à jour le 11/12/2026 d'après le code.
