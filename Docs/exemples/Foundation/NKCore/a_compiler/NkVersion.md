<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkVersion.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkVersion.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit des macros pour gérer le versioning de NKCore de manière
portable et maintenable, avec support pour les checks conditionnels.

## Exemple 1 : Affichage des informations de version au runtime

**Compilés le 25/12/2026 : `../version.cpp`** (sortie vérifiée par `../version.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`printf`/`<cstdio>`, `NKENTSEU_API_VERSION_AT_LEAST` et les fonctions `CoreInitialize*` des fragments n'existent pas (la bibliothèque standard est interdite, et il n'y a pas de macro de test de version d'API) ; `NK_FOUNDATION_LOG_*` existe bien (NKPlatform/NkFoundationLog.h) mais écrit sur la sortie d'erreur avec le chemin du fichier source, ce qui rend la sortie instable : l'exemple affiche avec NkPrintln et teste la version avec `NKENTSEU_VERSION_AT_LEAST` / `NKENTSEU_VERSION_EQUALS`.
`NKENTSEU_API_EXPERIMENTAL` s'écrit avec `NKENTSEU_DEPRECATED_MESSAGE`, macro qui n'est définie nulle part : l'utiliser ne compile pas (défaut du code, banc `banc_defaut_deprecated_message.cpp`). L'exemple 4 ne montre donc que `NKENTSEU_API_STABLE` et `NKENTSEU_API_INTERNAL`. CORRIGÉ le 26/12/2026 : `NKENTSEU_DEPRECATED_MESSAGE` est définie (NkCoreApi.h) et `NKENTSEU_API_EXPERIMENTAL` utilise `NKENTSEU_DEPRECATED_MSG`.
La date de construction (`NKENTSEU_BUILD_TIMESTAMP`) change à chaque compilation : ne la compare jamais dans un test.

```cpp fragment
#include "NKCore/NkVersion.h"
#include "NKPlatform/NkFoundationLog.h"

void LogVersionInfo() {
	NK_FOUNDATION_LOG_INFO("=== NKCore Version Information ===");
	NK_FOUNDATION_LOG_INFO("Framework : %s", NKENTSEU_FRAMEWORK_CORE_FULL_NAME);
	NK_FOUNDATION_LOG_INFO("API       : %d.%d.%d (encoded: 0x%08X)",
		NKENTSEU_API_VERSION_MAJOR,
		NKENTSEU_API_VERSION_MINOR,
		NKENTSEU_API_VERSION_PATCH,
		NKENTSEU_API_VERSION);
	NK_FOUNDATION_LOG_INFO("Build     : %s (#%d)",
		NKENTSEU_BUILD_TIMESTAMP,
		NKENTSEU_BUILD_NUMBER);
	NK_FOUNDATION_LOG_INFO("=================================");
}
```

## Exemple 2 : Sélection de code basée sur la version du framework

```cpp fragment
#include "NKCore/NkVersion.h"

void InitializeCore() {
	// Fonctionnalité ajoutée en version 1.2.0
	#if NKENTSEU_VERSION_AT_LEAST(1, 2, 0)
		CoreInitializeWithConfig(GetDefaultConfig());
	#else
		// Fallback pour les versions antérieures
		CoreInitializeLegacy();
	#endif

	// Workaround spécifique à une version buggy
	#if NKENTSEU_VERSION_EQUALS(1, 0, 3)
		ApplyKnownBugWorkaround_1_0_3();
	#endif
}
```

## Exemple 3 : Gestion de la compatibilité API dans une bibliothèque cliente

```cpp fragment
#include "NKCore/NkVersion.h"

// Fonction qui utilise l'API NKCore de manière compatible
void ClientFunction() {
	#if NKENTSEU_API_VERSION_AT_LEAST(2, 0, 0)
		// API v2+ : nouvelle signature
		nkcore::NewStyleFunction(param1, param2);
	#elif NKENTSEU_API_VERSION_AT_LEAST(1, 5, 0)
		// API v1.5+ : signature intermédiaire
		nkcore::TransitionalFunction(param1);
	#else
		// API v1.x ancienne : signature legacy
		nkcore::LegacyFunction();
	#endif
}
```

## Exemple 4 : Déclaration d'API avec marqueurs de stabilité

```cpp fragment
#include "NKCore/NkVersion.h"
#include "NKCore/NkCoreApi.h"  // Pour NKENTSEU_CORE_API

// API stable : prête pour la production
NKENTSEU_API_STABLE
NKENTSEU_CORE_API void StablePublicAPI(int value);

// API expérimentale : génère un warning d'utilisation
NKENTSEU_API_EXPERIMENTAL
NKENTSEU_CORE_API void ExperimentalFeature(const char* config);

// API interne : visibilité réduite, documentation-only sur Windows
NKENTSEU_API_INTERNAL
NKENTSEU_CORE_API void InternalHelperFunction();

// Utilisation dans le code client :
// - StablePublicAPI() : aucun warning
// - ExperimentalFeature() : warning "This API is experimental..."
// - InternalHelperFunction() : pas d'export sur GCC/Clang, documentation-only sur MSVC
```

## Exemple 5 : Surcharger les versions via le système de build (CMake)

```cpp fragment
# CMakeLists.txt pour NKCore

cmake_minimum_required(VERSION 3.15)
project(NKCore VERSION 1.2.3)  # Version du projet

# Propager la version vers les defines de compilation
target_compile_definitions(nkcore PRIVATE
	NKENTSEU_VERSION_CORE_MAJOR=${PROJECT_VERSION_MAJOR}
	NKENTSEU_VERSION_CORE_MINOR=${PROJECT_VERSION_MINOR}
	NKENTSEU_VERSION_CORE_PATCH=${PROJECT_VERSION_PATCH}
	NKENTSEU_BUILD_NUMBER=$ENV{CI_BUILD_NUMBER}  # Depuis l'environnement CI
)

# Pour un client qui veut vérifier la version minimale requise
target_compile_definitions(monapp PRIVATE
	NKENTSEU_REQUIRE_VERSION_MAJOR=1
	NKENTSEU_REQUIRE_VERSION_MINOR=2
	NKENTSEU_REQUIRE_VERSION_PATCH=0
)

# Dans le code du client :
// #if !NKENTSEU_VERSION_AT_LEAST( \
//     NKENTSEU_REQUIRE_VERSION_MAJOR, \
//     NKENTSEU_REQUIRE_VERSION_MINOR, \
//     NKENTSEU_REQUIRE_VERSION_PATCH)
// #error "NKCore version 1.2.0 or higher required"
// #endif
```

## Exemple 6 : Génération d'un rapport de compatibilité pour le support technique

```cpp fragment
#include "NKCore/NkVersion.h"
#include <cstdio>

void GenerateCompatibilityReport() {
	printf("=== NKCore Compatibility Report ===\n");
	printf("Framework Version : %s\n", NKENTSEU_VERSION_CORE_STRING);
	printf("API Version       : %d.%d.%d\n",
		NKENTSEU_API_VERSION_MAJOR,
		NKENTSEU_API_VERSION_MINOR,
		NKENTSEU_API_VERSION_PATCH);
	printf("Build Timestamp   : %s\n", NKENTSEU_BUILD_TIMESTAMP);
	printf("Build Number      : %d\n", NKENTSEU_BUILD_NUMBER);

	// Checks de compatibilité courants
	printf("\nFeature Availability:\n");
	printf("  NewFeatureX : %s\n",
		NKENTSEU_VERSION_AT_LEAST(1, 2, 0) ? "Yes" : "No");
	printf("  ExperimentalAPI : %s\n",
		NKENTSEU_API_VERSION_AT_LEAST(1, 5, 0) ? "Yes" : "No");

	printf("=================================\n");
}
```

## Exemple 7 : Combinaison avec d'autres modules NKCore/NKPlatform

```cpp fragment
#include "NKPlatform/NkPlatformDetect.h"   // NKENTSEU_PLATFORM_*
#include "NKPlatform/NkPlatformExport.h"   // NKENTSEU_DEPRECATED_MESSAGE
#include "NKCore/NkVersion.h"              // Version macros
#include "NKCore/NkCoreApi.h"              // NKENTSEU_CORE_API

// Fonction qui combine versioning, export, et détection plateforme
NKENTSEU_CORE_API NKENTSEU_DEPRECATED_MESSAGE("Use NewInit() in NKCore >= 1.3.0")
void LegacyInitialize() {
	// Logging avec informations de version
	#ifdef NKENTSEU_PLATFORM_WINDOWS
		OutputDebugStringA("LegacyInitialize called (NKCore " NKENTSEU_VERSION_CORE_STRING ")\n");
	#endif

	// Code conditionnel basé sur la version
	#if NKENTSEU_VERSION_AT_LEAST(1, 1, 0)
		UseNewInitializationPath();
	#else
		UseLegacyInitializationPath();
	#endif
}

// Nouvelle API stable (sans dépréciation)
NKENTSEU_API_STABLE
NKENTSEU_CORE_API void NewInitialize(const Config* cfg) {
	// Implémentation moderne
}
```
