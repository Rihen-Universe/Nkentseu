<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkBuiltin.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkBuiltin.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit des macros utilitaires pour le débogage, le logging et
l'instrumentation du code NKCore.

## Exemple 1 : Utilisation des builtins de compilation pour logging manuel

**Compilés le 25/12/2026 : `../outils_noyau.cpp`** (sortie vérifiée par `../outils_noyau.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`printf`/`<cstdio>`, `NK_FOUNDATION_LOG_*` (sortie stderr instable) et les types `Data`, `Result`, `Frame`... des fragments n'existent pas : l'exemple écrit les siens et branche les journaux sur une liste de messages.
`NKENTSEU_LOG_ERROR/WARNING/INFO(msg)` prennent UN SEUL argument : le format `printf` avec arguments des fragments 5 et 6 ne compile pas, il faut composer le texte avant. Ces macros sont des squelettes : sans `NKENTSEU_LOG_*_CONTEXT_IMPL` défini AVANT l'inclusion, elles appellent `nkentseu::log::Error/Warning/Info`, de simples coquilles qui ne font RIEN : les messages sont perdus sans bruit.
`NKENTSEU_TODO`, `NKENTSEU_FIXME` et `NKENTSEU_NOTE` produisent un message de compilation que clang compte comme avertissement (`-W#pragma-messages`) : à n'écrire que pour le signaler volontairement. `NKENTSEU_ASSERT_MSG` vient de `Assert/NkAssert.h` ; `NKENTSEU_PROFILE_SCOPE` est vide tant que `NKENTSEU_ENABLE_PROFILING` n'est pas défini.
`NKENTSEU_TEST_EQUAL` affiche les EXPRESSIONS comparées, pas leurs valeurs.

```cpp fragment
#include "NKCore/NkBuiltin.h"
#include <cstdio>

void DebugPrintContext() {
	// Affichage simple avec contexte automatique
	printf("[%s:%d] %s\n",
		NKENTSEU_BUILTIN_FILE,
		NKENTSEU_BUILTIN_LINE,
		NKENTSEU_BUILTIN_FUNCTION);
	// Output typique : [myproject/src/main.cpp:42] void DebugPrintContext()
}

void LogBuildInfo() {
	// Affichage des informations de build pour diagnostic
	printf("Build timestamp: %s\n", NKENTSEU_BUILTIN_TIMESTAMP);
	printf("Compiled on: %s at %s\n", NKENTSEU_BUILTIN_DATE, NKENTSEU_BUILTIN_TIME);
}
```

## Exemple 2 : Macros de débogage TODO/FIXME pendant le développement

```cpp fragment
#include "NKCore/NkBuiltin.h"

void LegacyDataProcessor(Data* data) {
	// Signalisation de dette technique pour revue future
	NKENTSEU_TODO("Migrate to new DataProcessorV2 API by Q3 2026");

	// Marqueur de bug connu avec description
	NKENTSEU_FIXME("Handle null data pointer gracefully instead of crashing");
	if (!data) {
		// Workaround temporaire
		return;
	}

	// Note informative pour les mainteneurs
	NKENTSEU_NOTE("Complexity: O(n²) - consider hash-based optimization for large datasets");

	// ... implémentation legacy ...
}

// Output de compilation (GCC/Clang) :
// note: TODO at processor.cpp:15: Migrate to new DataProcessorV2 API by Q3 2026
// note: FIXME at processor.cpp:18: Handle null data pointer gracefully instead of crashing
// note: NOTE at processor.cpp:25: Complexity: O(n²) - consider hash-based optimization...
```

## Exemple 3 : Assertions améliorées pour validation de préconditions

```cpp fragment
#include "NKCore/NkBuiltin.h"

Result InitializeSubsystem(Config* config, Logger* logger) {
	// Validation avec message explicite et contexte automatique
	NKENTSEU_ASSERT_MSG(config != nullptr, "Config pointer cannot be null");
	NKENTSEU_ASSERT_MSG(logger != nullptr, "Logger pointer cannot be null");
	NKENTSEU_ASSERT_MSG(config->IsValid(), "Config validation failed");

	// Assertion simple pour invariants internes
	NKENTSEU_SIMPLE_ASSERT(config->GetVersion() >= MIN_SUPPORTED_VERSION);

	// ... initialisation ...
	return Result::Success;
}

// En cas d'échec (après connexion à un logger réel) :
// [ERROR] init.cpp:23 in InitializeSubsystem: Config pointer cannot be null
```

## Exemple 4 : Profiling scope-based pour analyse de performance

```cpp fragment
#include "NKCore/NkBuiltin.h"

// Activer le profiling via flag de compilation :
// -DNKENTSEU_ENABLE_PROFILING

void ProcessFrame(const Frame& frame) {
	// Profiling de la fonction entière
	NKENTSEU_PROFILE_SCOPE("ProcessFrame");

	// Sous-sections pour analyse granulaire
	{
		NKENTSEU_PROFILE_SCOPE("InputValidation");
		if (!frame.IsValid()) {
			return;
		}
	}

	{
		NKENTSEU_PROFILE_SCOPE("PhysicsUpdate");
		UpdatePhysics(frame.GetDeltaTime());
	}

	{
		NKENTSEU_PROFILE_SCOPE("Rendering");
		RenderScene(frame.GetViewMatrix());
	}

	// À l'exécution avec profiling activé :
	// [PROFILER] ProcessFrame: 16.2ms
	//   ├─ InputValidation: 0.3ms
	//   ├─ PhysicsUpdate: 8.1ms
	//   └─ Rendering: 7.8ms
}
```

## Exemple 5 : Logging hiérarchisé avec contexte automatique

```cpp fragment
#include "NKCore/NkBuiltin.h"
// Note: NKENTSEU_LOG_ERROR_CONTEXT etc. doivent être connectés à un logger réel

bool LoadAsset(const char* assetPath, Asset& outAsset) {
	NKENTSEU_LOG_INFO("Loading asset: %s", assetPath);

	if (!assetPath || !*assetPath) {
		NKENTSEU_LOG_ERROR("Asset path is null or empty");
		return false;
	}

	FileHandle file = OpenFile(assetPath);
	if (!file.IsValid()) {
		NKENTSEU_LOG_WARNING("Asset file not found: %s", assetPath);
		return false;
	}

	if (!ParseAsset(file, outAsset)) {
		NKENTSEU_LOG_ERROR("Failed to parse asset: %s", assetPath);
		return false;
	}

	NKENTSEU_LOG_INFO("Successfully loaded asset: %s", assetPath);
	return true;
}

// Output typique avec logger connecté :
// [INFO] asset_loader.cpp:45 in LoadAsset: Loading asset: textures/brick.png
// [WARNING] asset_loader.cpp:52 in LoadAsset: Asset file not found: textures/brick.png
```

## Exemple 6 : Gestion de flux de contrôle avec macros utilitaires

```cpp fragment
#include "NKCore/NkBuiltin.h"

Result ProcessBatch(Batch* batch) {
	// Validation rapide avec retour automatique
	NKENTSEU_CHECK_RETURN(batch != nullptr, Result::Error_NullPointer);
	NKENTSEU_CHECK_RETURN(batch->itemCount > 0, Result::Error_EmptyBatch);

	size_t processedCount = 0;
	for (size_t i = 0; i < batch->itemCount; ++i) {
		Item& item = batch->items[i];

		// Skip les items invalides sans interrompre la boucle
		NKENTSEU_CHECK_CONTINUE(item.IsValid());

		// Déclaration de variable de debug avec suppression de warning "unused"
		NKENTSEU_DECLARE_WITH_CONTEXT(int, debugCounter, static_cast<int>(i));

		if (!ProcessItem(item)) {
			NKENTSEU_LOG_WARNING("Failed to process item %zu", i);
			continue;
		}

		++processedCount;
	}

	return (processedCount > 0) ? Result::Success : Result::Warning_NoItemsProcessed;
}
```

## Exemple 7 : Tests unitaires simples avec macros dédiées

```cpp fragment
#include "NKCore/NkBuiltin.h"

// Fonction de test retournant bool : true = tous les tests passés
bool Test_MathUtils() {
	// Assertion d'égalité avec affichage des expressions en cas d'échec
	NKENTSEU_TEST_EQUAL(Clamp(5, 0, 10), 5, "Clamp should return value within range");
	NKENTSEU_TEST_EQUAL(Clamp(-1, 0, 10), 0, "Clamp should return min when value < min");
	NKENTSEU_TEST_EQUAL(Clamp(15, 0, 10), 10, "Clamp should return max when value > max");

	// Assertion générique avec message personnalisé
	NKENTSEU_TEST_ASSERT(IsPowerOfTwo(256), "256 should be recognized as power of two");
	NKENTSEU_TEST_ASSERT(!IsPowerOfTwo(255), "255 should not be power of two");

	// Tous les tests ont passé
	return true;
}

// En cas d'échec du premier test :
// [ERROR] test_math.cpp:12 in Test_MathUtils: Test failed: Clamp should return... (actual: Clamp(-1,0,10),
  expected: 0)

// Exécution des tests
void RunAllTests() {
	if (Test_MathUtils()) {
		printf("✓ MathUtils tests passed\n");
	} else {
		printf("✗ MathUtils tests failed\n");
	}
	// ... autres tests ...
}
```

## Exemple 8 : Combinaison avec d'autres modules NKCore

```cpp fragment
#include "NKCore/NkBuiltin.h"
#include "NKCore/NkTypes.h"
#include "NKPlatform/NkFoundationLog.h"  // Logger réel du projet

// Redéfinition des macros de logging pour utiliser le logger du projet
#define NKENTSEU_LOG_ERROR_CONTEXT_IMPL(msg, file, line, func) \
	NK_FOUNDATION_LOG_ERROR("[%s:%d] %s - %s", file, line, func, msg)

#define NKENTSEU_LOG_WARNING_CONTEXT_IMPL(msg, file, line, func) \
	NK_FOUNDATION_LOG_WARNING("[%s:%d] %s - %s", file, line, func, msg)

#define NKENTSEU_LOG_INFO_CONTEXT_IMPL(msg, file, line, func) \
	NK_FOUNDATION_LOG_INFO("[%s:%d] %s - %s", file, line, func, msg)

// Maintenant les macros NKENTSEU_LOG_* utilisent automatiquement le logger réel
class ResourceManager {
public:
	bool LoadResource(const char* path) {
		NKENTSEU_LOG_INFO("Loading resource: %s", path);

		NKENTSEU_CHECK_RETURN(path != nullptr, false);

		// ... chargement ...

		return true;
	}
};
```
