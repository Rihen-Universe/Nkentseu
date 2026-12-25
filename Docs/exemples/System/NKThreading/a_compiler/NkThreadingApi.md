<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkThreadingApi.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkThreadingApi.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit les macros pour gérer la visibilité des symboles du module
NKThreading, avec support multiplateforme et multi-compilateur.

## Exemple 1 : Déclaration d'une fonction publique NKThreading (style C)

**Compilés le 25/12/2026 : `../api_threading.cpp`** (sortie vérifiée par `../api_threading.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- le nom de l'en-tête est `NKThreading/NkThreadingApi.h` (et non `NKThreadingApi.h`, que la page écrit partout) :
  sur un système de fichiers qui distingue les majuscules, l'inclusion du fragment échoue ;
- `NKENTSEU_THREADING_EXTERN_C_BEGIN` et `_END` n'existent pas : ce sont `NKENTSEU_EXTERN_C_BEGIN` et `_END`
  (NKPlatform/NkPlatformExport.h) ; `NKENTSEU_THREADING_DEPRECATED_MESSAGE` n'existe pas non plus : c'est
  `NKENTSEU_DEPRECATED_MSG(message)` (NKPlatform/NkCompilerDetect.h) ; l'appel d'une fonction ainsi marquée produit
  bien un avertissement (mesuré : « 'Ancienne' is deprecated: ancienne ») ;
- `uint32_t` (exemple 1) : le code Nkentseu écrit `nk_uint32` ; `<functional>`, `<atomic>`, `<iostream>`,
  `std::function`, `std::atomic` : la bibliothèque standard n'entre pas dans le code Nkentseu ; `NkThreadPool::Task`
  (le type `Task` de `NkThreadPool.h`), `NkAtomic<T>` (NKCore/NkAtomic.h) à la place ;
- exemple 2 : une classe `ThreadPool` n'existe pas dans `nkentseu::threading` (c'est `NkThreadPool`, sans
  `Submit` ni `IsRunning` : `Enqueue`, `Shutdown`) ; l'exemple écrit une petite classe `PoolMinimal` qui montre les
  macros d'export et d'inline ; un `NKENTSEU_THREADING_API` sur chaque méthode est inutile quand la classe
  porte déjà `NKENTSEU_THREADING_CLASS_EXPORT` ;
- exemples 3 et 4 sont du CMake et exemples 4 et 5 du code qui cite `NKThreading/ThreadPool.h`, `Mutex.h`,
  `Atomic.h`, `AtomicCounter` : ces fichiers et ce type n'existent pas ; NKThreading se construit par Jenga ;
- exemple 5 : le mode « en-têtes seuls » (`NKENTSEU_THREADING_HEADER_ONLY`) est reconnu par les macros mais le module
  a des fichiers `.cpp` : il n'est pas réellement sans bibliothèque ; l'exemple compilé dit le mode réellement
  utilisé (statique) ;
- exemple 7 : `NK_FOUNDATION_LOG_INFO` existe (NKPlatform/NkFoundationLog.h), `InitializeWindowsThreadingOptimizations`
  et ses frères n'existent pas ; `NKENTSEU_STRINGIZE`, utilisé par NkThreadingApi.h sous `NKENTSEU_THREADING_DEBUG`,
  n'existe pas non plus : définir `NKENTSEU_THREADING_DEBUG` arrête la compilation (« pragma message requires
  parenthesized string », défaut du CODE, CORRIGÉ le 25/12/2026 : l'en-tête met désormais la valeur en chaîne par une macro locale) ;
- exemple 8 : `NKENTSEU_ALIGN_64` placé sur la STRUCTURE n'aligne que la structure : les trois compteurs restent aux
  décalages 0, 8 et 16 dans une structure de 64 octets (mesuré), contrairement au commentaire « Offset 0-63, 64-127,
  128-191 » ; pour une ligne de cache par compteur, l'attribut va sur CHAQUE membre (192 octets, décalages 0, 64,
  128, mesuré).

```cpp fragment
// Dans nkthreading_public.h :
#include "NKThreading/NKThreadingApi.h"

NKENTSEU_THREADING_EXTERN_C_BEGIN

// Fonction C publique exportée pour l'initialisation du module
NKENTSEU_THREADING_API void Threading_Initialize(void);

// Fonction C publique pour la libération des ressources
NKENTSEU_THREADING_API void Threading_Shutdown(void);

// Fonction C publique pour récupérer la version du module
NKENTSEU_THREADING_API uint32_t Threading_GetVersion(void);

NKENTSEU_THREADING_EXTERN_C_END

// Dans nkthreading.cpp :
#include "nkthreading_public.h"

void Threading_Initialize(void) {
	// Implémentation de l'initialisation des primitives de threading...
}

void Threading_Shutdown(void) {
	// Implémentation du nettoyage des ressources threading...
}

uint32_t Threading_GetVersion(void) {
	return 0x010200;  // Version 1.2.0 encodée en hexadécimal
}
```

## Exemple 2 : Déclaration d'une classe publique NKThreading (style C++)

```cpp fragment
// Dans ThreadPool.h :
#include "NKThreading/NKThreadingApi.h"
#include <functional>

namespace nkentseu {
namespace threading {

	class NKENTSEU_THREADING_CLASS_EXPORT ThreadPool {
	public:
		// Constructeur avec paramètres de configuration
		NKENTSEU_THREADING_API explicit ThreadPool(size_t threadCount);

		// Destructeur virtuel pour polymorphisme sécurisé
		NKENTSEU_THREADING_API virtual ~ThreadPool();

		// Soumission d'une tâche au pool de threads
		NKENTSEU_THREADING_API void Submit(std::function<void()> task);

		// Arrêt gracieux du pool de threads
		NKENTSEU_THREADING_API void Shutdown();

		// Vérification de l'état d'initialisation
		NKENTSEU_THREADING_API bool IsRunning() const;

		// Fonction inline critique pour performance (accès rapide)
		NKENTSEU_THREADING_API_FORCE_INLINE size_t GetActiveThreadCount() const {
			return m_activeThreads.load(std::memory_order_relaxed);
		}

		// Fonction no-inline pour faciliter le profiling et le debugging
		NKENTSEU_THREADING_API_NO_INLINE void DumpStatistics() const;

	protected:
		// Méthode protégée pour extension par héritage
		NKENTSEU_THREADING_API virtual void OnThreadStart();

		NKENTSEU_THREADING_API virtual void OnThreadEnd();

	private:
		// Méthode privée : pas d'export nécessaire (implémentation interne)
		void WorkerThreadFunction();

		// Membres privés : gestion interne du pool
		std::atomic<size_t> m_activeThreads;
		std::atomic<bool> m_shutdown;
		// ... autres membres privés ...
	};

} // namespace threading
} // namespace nkentseu
```

## Exemple 3 : Gestion des modes de build via CMake pour NKThreading

```cpp fragment
# CMakeLists.txt pour NKThreading

cmake_minimum_required(VERSION 3.15)
project(NKThreading VERSION 1.2.0 LANGUAGES CXX)

# Options de build configurables par l'utilisateur
option(NKTHREADING_BUILD_SHARED "Build NKThreading as shared library" ON)
option(NKTHREADING_HEADER_ONLY "Use NKThreading in header-only mode" OFF)
option(NKTHREADING_ENABLE_SANITIZERS "Enable thread sanitizers for debug" OFF)

# Configuration des defines de compilation
if(NKTHREADING_HEADER_ONLY)
	add_definitions(-DNKENTSEU_THREADING_HEADER_ONLY)
elseif(NKTHREADING_BUILD_SHARED)
	add_definitions(-DNKENTSEU_THREADING_BUILD_SHARED_LIB)
	set(NKTHREADING_LIBRARY_TYPE SHARED)
else()
	add_definitions(-DNKENTSEU_THREADING_STATIC_LIB)
	set(NKTHREADING_LIBRARY_TYPE STATIC)
endif()

# Création de la bibliothèque avec le type configuré
add_library(nkthreading ${NKTHREADING_LIBRARY_TYPE}
	src/ThreadPool.cpp
	src/Mutex.cpp
	src/ConditionVariable.cpp
	src/ThreadLocal.cpp
	# ... autres fichiers sources du module ...
)

# Configuration des propriétés de la cible
set_target_properties(nkthreading PROPERTIES
	VERSION ${PROJECT_VERSION}
	SOVERSION ${PROJECT_VERSION_MAJOR}
	CXX_STANDARD 17
	CXX_STANDARD_REQUIRED ON
)

# Installation des en-têtes publics dans l'arborescence include
install(DIRECTORY include/NKThreading DESTINATION include)

# Exposition des include directories pour les consommateurs
target_include_directories(nkthreading PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
	$<INSTALL_INTERFACE:include>
)

# Liaison avec les dépendances requises (NKPlatform)
target_link_libraries(nkthreading PUBLIC NKPlatform::NKPlatform)

# Configuration optionnelle des sanitizers pour le debug
if(NKTHREADING_ENABLE_SANITIZERS AND CMAKE_BUILD_TYPE STREQUAL "Debug")
	target_compile_options(nkthreading PRIVATE -fsanitize=thread)
	target_link_options(nkthreading PRIVATE -fsanitize=thread)
endif()
```

## Exemple 4 : Utilisation de NKThreading dans une application cliente

```cpp fragment
// Dans l'application cliente (CMakeLists.txt) :

find_package(NKThreading REQUIRED CONFIG)

add_executable(monapp main.cpp worker.cpp)

# Liaison avec la bibliothèque NKThreading
target_link_libraries(monapp PRIVATE NKThreading::NKThreading)

# Gestion automatique du mode d'import/export via le package config
# Définir manuellement uniquement si le package ne gère pas les defines :
# target_compile_definitions(monapp PRIVATE NKENTSEU_THREADING_STATIC_LIB)

// Dans main.cpp :
#include <NKThreading/ThreadPool.h>
#include <NKThreading/Mutex.h>
#include <iostream>

int main() {
	// Initialisation du pool avec 4 threads workers
	nkentseu::threading::ThreadPool pool(4);

	// Soumission de tâches concurrentes
	for (int i = 0; i < 100; ++i) {
		pool.Submit([i]() {
			// Traitement parallèle de l'itération i
			std::cout << "Task " << i << " executed\n";
		});
	}

	// Attente de la complétion et nettoyage
	pool.Shutdown();

	return 0;
}
```

## Exemple 5 : Mode header-only pour NKThreading (intégration légère)

```cpp fragment
// Pour utiliser NKThreading en mode header-only :

// 1. Définir la macro AVANT toute inclusion des headers du module
#define NKENTSEU_THREADING_HEADER_ONLY
#include <NKThreading/NKThreadingApi.h>
#include <NKThreading/ThreadPool.h>
#include <NKThreading/Atomic.h>

// 2. Toutes les fonctions marquées inline sont compilées dans chaque TU
// 3. Aucun fichier .lib/.dll/.so n'est requis au linkage
// 4. Idéal pour les petits projets, les tests unitaires, ou l'embarqué

void LightweightParallelProcessing() {
	// Le pool est entièrement inline en mode header-only
	nkentseu::threading::ThreadPool pool(2);

	nkentseu::threading::AtomicCounter counter;

	for (int i = 0; i < 10; ++i) {
		pool.Submit([&counter]() {
			counter.Increment();  // Appel inline optimisé
		});
	}

	pool.Shutdown();
}

// Note importante :
// Le mode header-only peut augmenter la taille du binaire final
// car le code des fonctions inline est dupliqué dans chaque unité
// de traduction. À utiliser avec discernement pour les gros projets.
```

## Exemple 6 : Dépréciation et migration d'API NKThreading

```cpp fragment
#include <NKThreading/NKThreadingApi.h>

// Ancienne API dépréciée - sera retirée dans la version 2.0
NKENTSEU_THREADING_DEPRECATED_MESSAGE("Utiliser ThreadPool::Submit(std::function<void()>)")
NKENTSEU_THREADING_API void LegacySubmitTask(void (*callback)(void*), void* userData);

// Nouvelle API recommandée avec std::function pour plus de flexibilité
NKENTSEU_THREADING_API bool ThreadPool_SubmitTask(std::function<void()> task);

// Dans le code client pour une migration progressive :
void MigrateThreadingCode() {
	// Appel à l'ancienne API - génère un warning de dépréciation
	// LegacySubmitTask(&OldCallback, userData);

	// Migration vers la nouvelle API avec lambda capture
	ThreadPool_SubmitTask([userData]() {
		// Nouvelle implémentation avec capture de contexte
		ProcessData(userData);
	});
}
```

## Exemple 7 : Combinaison NKThreading + NKPlatform pour code multi-module

```cpp fragment
#include <NKPlatform/NkPlatformDetect.h>      // NKENTSEU_PLATFORM_*
#include <NKPlatform/NkPlatformExport.h>      // NKENTSEU_PLATFORM_API
#include <NKThreading/NKThreadingApi.h>       // NKENTSEU_THREADING_API

// Fonction qui orchestre l'initialisation croisée des modules
NKENTSEU_THREADING_API void CrossModuleThreadingInit() {
	// Logging via le module NKPlatform pour le diagnostic
	NK_FOUNDATION_LOG_INFO("Initializing threading subsystem...");

	// Affichage du mode de build actuel pour le debugging
	#if defined(NKENTSEU_THREADING_BUILD_SHARED_LIB)
		NK_FOUNDATION_LOG_DEBUG("NKThreading mode: Shared DLL");
	#elif defined(NKENTSEU_THREADING_STATIC_LIB)
		NK_FOUNDATION_LOG_DEBUG("NKThreading mode: Static library");
	#elif defined(NKENTSEU_THREADING_HEADER_ONLY)
		NK_FOUNDATION_LOG_DEBUG("NKThreading mode: Header-only");
	#else
		NK_FOUNDATION_LOG_DEBUG("NKThreading mode: DLL import (default)");
	#endif

	// Code spécifique à la plateforme pour l'optimisation threading
	#ifdef NKENTSEU_PLATFORM_WINDOWS
		// Configuration Windows : affinité des threads, priorité, etc.
		InitializeWindowsThreadingOptimizations();
	#elif defined(NKENTSEU_PLATFORM_LINUX)
		// Configuration Linux : scheduling policy, CPU affinity, etc.
		InitializeLinuxThreadingOptimizations();
	#elif defined(NKENTSEU_PLATFORM_MACOS)
		// Configuration macOS : QoS classes, thread naming, etc.
		InitializeMacOSThreadingOptimizations();
	#endif

	// Finalisation de l'initialisation croisée
	NK_FOUNDATION_LOG_INFO("Threading subsystem ready");
}
```

## Exemple 8 : Structures alignées pour performances thread-safe

```cpp fragment
#include <NKThreading/NKThreadingApi.h>
#include <atomic>

// Structure optimisée pour éviter le false sharing entre threads
// Alignement sur ligne de cache typique (64 bytes)
struct NKENTSEU_ALIGN_64 NKENTSEU_THREADING_CLASS_EXPORT CacheAlignedCounters {
	// Chaque compteur occupe sa propre ligne de cache
	std::atomic<uint64_t> readCount;   // Offset 0-63
	std::atomic<uint64_t> writeCount;  // Offset 64-127
	std::atomic<uint64_t> errorCount;  // Offset 128-191

	// Méthode inline pour lecture performante
	NKENTSEU_THREADING_API_FORCE_INLINE uint64_t GetTotalOperations() const {
		return readCount.load(std::memory_order_relaxed) +
			   writeCount.load(std::memory_order_relaxed);
	}
};

// Utilisation dans un contexte multi-threadé :
void ThreadSafeProcessing() {
	static CacheAlignedCounters stats;  // Alignement garanti par la macro

	// Thread 1 : incrémente readCount
	// Thread 2 : incrémente writeCount
	// Aucun false sharing grâce à l'alignement NKENTSEU_ALIGN_64
}
```
