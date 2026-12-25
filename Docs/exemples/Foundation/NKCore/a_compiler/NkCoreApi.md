<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkCoreApi.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkCoreApi.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../api_noyau.cpp`** (sortie vérifiée par `../api_noyau.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`NKENTSEU_CORE_EXTERN_C_BEGIN/END`, `NKENTSEU_CORE_DEPRECATED_MESSAGE` et la classe `CoreManager` (et son en-tête `NKCore/CoreManager.h`) n'existent pas : le lien C vient de NKPlatform (`NKENTSEU_EXTERN_C_BEGIN/END`), la dépréciation de `NKENTSEU_DEPRECATED`. Les fragments CMake (exemples 3 et 4) restent illustratifs.
Défaut du code : `NKENTSEU_DEPRECATED_MESSAGE(msg)` est utilisée par NkCoreApi.h, NkVersion.h (`NKENTSEU_API_EXPERIMENTAL`), NkContainersApi.h et NkMathApi.h mais n'est définie NULLE PART : toute utilisation échoue à la compilation. Banc : `banc_defaut_deprecated_message.cpp` (erreur de compilation). CORRIGÉ le 26/12/2026 : NkCoreApi.h définit désormais `NKENTSEU_DEPRECATED_MESSAGE(msg)` (rattachée à `NKENTSEU_DEPRECATED_MSG`).
Dans une construction statique (`NKENTSEU_CORE_STATIC_LIB`), `NKENTSEU_CORE_API` est vide ; `NKENTSEU_CORE_API_FORCE_INLINE` reste utilisable sur une méthode.

```cpp fragment
// Exemple 1 : Déclaration d'une fonction publique NKCore
#include "NKCore/NkCoreApi.h"

NKENTSEU_CORE_EXTERN_C_BEGIN
NKENTSEU_CORE_API void Core_Initialize(void);
NKENTSEU_CORE_API void Core_Shutdown(void);
NKENTSEU_CORE_EXTERN_C_END

// Exemple 2 : Déclaration d'une classe avec dépréciation (via NKPlatform)
#include "NKCore/NkCoreApi.h"

class NKENTSEU_CORE_CLASS_EXPORT CoreManager {
public:
	CoreManager();
	~CoreManager();

	// Dépréciation via macro NKPlatform (pas de duplication)
	NKENTSEU_DEPRECATED_MESSAGE("Utiliser Initialize(const Config&)")
	bool Initialize(const char* path);

	void Shutdown();

	// Fonction inline critique
	NKENTSEU_CORE_API_FORCE_INLINE int GetVersion() const {
		return 0x010200;
	}
};

// Exemple 3 : Alignement via macro NKPlatform (pas de duplication)
struct NKENTSEU_ALIGN_32 NKENTSEU_CORE_CLASS_EXPORT SimdBuffer {
	float data[16];  // 64 bytes, aligné pour AVX
};

// Exemple 4 : Modes de build indépendants (CMake)
// NKPlatform en DLL, NKCore en static :
//   target_compile_definitions(nkcore PRIVATE NKENTSEU_CORE_STATIC_LIB)
//   target_compile_definitions(nkcore PRIVATE NKENTSEU_BUILD_SHARED_LIB)  # Pour NKPlatform
//
// NKPlatform en static, NKCore en DLL :
//   target_compile_definitions(nkcore PRIVATE NKENTSEU_CORE_BUILD_SHARED_LIB)
//   target_compile_definitions(nkcore PRIVATE NKENTSEU_STATIC_LIB)  # Pour NKPlatform

// Exemple 5 : Utilisation dans le code client
#include <NKCore/CoreManager.h>

int main() {
	nkentseu::core::CoreManager manager;
	if (manager.Initialize("config.ini")) {
		// ...
		manager.Shutdown();
	}
	return 0;
}
```

Ce fichier fournit les macros pour gérer la visibilité des symboles du module
NKCore, avec support multiplateforme et multi-compilateur.

## Exemple 1 : Déclaration d'une fonction publique NKCore

```cpp fragment
// Dans nkcore_public.h :
#include "NKCore/NkCoreApi.h"

NKENTSEU_CORE_EXTERN_C_BEGIN

// Fonction C publique exportée
NKENTSEU_CORE_API void Core_Initialize(void);
NKENTSEU_CORE_API void Core_Shutdown(void);
NKENTSEU_CORE_API int Core_GetVersion(void);

NKENTSEU_CORE_EXTERN_C_END

// Dans nkcore.cpp :
#include "nkcore_public.h"

void Core_Initialize(void) {
	// Implémentation...
}

void Core_Shutdown(void) {
	// Implémentation...
}

int Core_GetVersion(void) {
	return 0x010200;  // Version 1.2.0
}
```

## Exemple 2 : Déclaration d'une classe publique NKCore

```cpp fragment
// Dans CoreManager.h :
#include "NKCore/NkCoreApi.h"

class NKENTSEU_CORE_CLASS_EXPORT CoreManager {
public:
	NKENTSEU_CORE_API CoreManager();
	NKENTSEU_CORE_API ~CoreManager();

	NKENTSEU_CORE_API bool Initialize(const char* configPath);
	NKENTSEU_CORE_API void Shutdown();
	NKENTSEU_CORE_API bool IsInitialized() const;

	// Fonction inline exportée pour performance
	NKENTSEU_CORE_API_FORCE_INLINE const char* GetAppName() const {
		return m_appName;
	}

private:
	// Méthode privée : pas d'export nécessaire
	void InternalCleanup();

	char* m_appName;
	bool m_initialized;
};
```

## Exemple 3 : Gestion des modes de build via CMake

```cpp fragment
# CMakeLists.txt pour NKCore

cmake_minimum_required(VERSION 3.15)
project(NKCore VERSION 1.2.0)

# Options de build
option(NKCORE_BUILD_SHARED "Build NKCore as shared library" ON)
option(NKCORE_HEADER_ONLY "Use NKCore in header-only mode" OFF)

# Configuration des defines
if(NKCORE_HEADER_ONLY)
	add_definitions(-DNKENTSEU_CORE_HEADER_ONLY)
elseif(NKCORE_BUILD_SHARED)
	add_definitions(-DNKENTSEU_CORE_BUILD_SHARED_LIB)
	set(NKCORE_LIBRARY_TYPE SHARED)
else()
	add_definitions(-DNKENTSEU_CORE_STATIC_LIB)
	set(NKCORE_LIBRARY_TYPE STATIC)
endif()

# Création de la bibliothèque
add_library(nkcore ${NKCORE_LIBRARY_TYPE}
	src/CoreManager.cpp
	src/CoreLogger.cpp
	# ... autres fichiers sources
)

# Installation des en-têtes publics
install(DIRECTORY include/NKCore DESTINATION include)

# Pour les consommateurs de NKCore
target_include_directories(nkcore PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
	$<INSTALL_INTERFACE:include>
)
```

## Exemple 4 : Utilisation de NKCore dans une application cliente

```cpp fragment
// Dans l'application cliente (CMakeLists.txt) :

find_package(NKCore REQUIRED)

add_executable(monapp main.cpp)
target_link_libraries(monapp PRIVATE NKCore::NKCore)

# Si NKCore est en mode DLL, le define d'import est géré par le package
# Sinon, définir manuellement si nécessaire :
# target_compile_definitions(monapp PRIVATE NKENTSEU_CORE_STATIC_LIB)

// Dans main.cpp :
#include <NKCore/CoreManager.h>

int main() {
	nkentseu::core::CoreManager manager;

	if (manager.Initialize("config.ini")) {
		// Utiliser le core...
		manager.Shutdown();
	}

	return 0;
}
```

## Exemple 5 : Mode header-only pour NKCore

```cpp fragment
// Pour utiliser NKCore en mode header-only :

// 1. Définir la macro avant toute inclusion
#define NKENTSEU_CORE_HEADER_ONLY
#include <NKCore/NkCoreApi.h>
#include <NKCore/CoreManager.h>

// 2. Toutes les fonctions sont inline, pas de linkage nécessaire
// 3. Idéal pour les petits projets ou l'intégration directe

void QuickStart() {
	nkentseu::core::CoreManager manager;  // Tout est inline
	// ... utilisation ...
}

// Note : Le mode header-only peut augmenter la taille du binaire
// car le code est dupliqué dans chaque unité de traduction.
```

## Exemple 6 : Dépréciation et migration d'API NKCore

```cpp fragment
#include <NKCore/NkCoreApi.h>

// Ancienne API dépréciée
NKENTSEU_CORE_DEPRECATED_MESSAGE("Utiliser CoreManager::Initialize()")
NKENTSEU_CORE_API void Legacy_Init(const char* path);

// Nouvelle API recommandée
NKENTSEU_CORE_API bool CoreManager_Initialize(const char* configPath);

// Dans le code client :
void MigrateCode() {
	// Ceci génère un warning de dépréciation :
	// Legacy_Init("old_config.ini");

	// Utiliser la nouvelle API :
	CoreManager_Initialize("new_config.ini");
}
```

## Exemple 7 : Combinaison avec NKPlatform pour code multi-module

```cpp fragment
#include <NKPlatform/NkPlatformDetect.h>   // NKENTSEU_PLATFORM_*
#include <NKPlatform/NkPlatformExport.h>   // NKENTSEU_PLATFORM_API
#include <NKCore/NkCoreApi.h>              // NKENTSEU_CORE_API

// Fonction qui utilise les deux modules
NKENTSEU_CORE_API void CrossModuleInit() {
	// Logging via NKPlatform
	NK_FOUNDATION_LOG_INFO("Initializing cross-module...");

	// Configuration via NKCore
	#if defined(NKENTSEU_CORE_BUILD_SHARED_LIB)
		NK_FOUNDATION_LOG_DEBUG("NKCore mode: Shared DLL");
	#elif defined(NKENTSEU_CORE_STATIC_LIB)
		NK_FOUNDATION_LOG_DEBUG("NKCore mode: Static library");
	#endif

	// Code spécifique à la plateforme
	#ifdef NKENTSEU_PLATFORM_WINDOWS
		InitializeWindowsSpecific();
	#elif defined(NKENTSEU_PLATFORM_LINUX)
		InitializeLinuxSpecific();
	#endif
}
```
