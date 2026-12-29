// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NKThreading.h
// =============================================================================
// Description :
//   Header principal du module NKThreading : point d'entrée unique pour
//   accéder à toutes les primitives de synchronisation et de parallélisme.
//
// Objectif :
//   - Fournir un include unique pour accéder à l'ensemble du module
//   - Garantir un ordre d'inclusion cohérent et sans conflits
//   - Documenter clairement les composants disponibles et leurs cas d'usage
//   - Faciliter la migration et l'adoption du module par les nouveaux développeurs
//
// Architecture :
//   - Inclut tous les headers publics du module dans un ordre logique
//   - N'expose que les APIs publiques stables (pas d'implémentations internes)
//   - Compatible avec le pattern Pimpl : les détails restent cachés dans les .cpp
//
// Composants inclus :
//   🔹 Primitives de base       : NkMutex, NkRecursiveMutex, NkSpinLock
//   🔹 Synchronisation avancée : NkConditionVariable, NkSemaphore, NkSharedMutex
//   🔹 Synchronisation de phase: NkBarrier, NkLatch, NkEvent
//   🔹 Accès concurrent        : NkReaderWriterLock (+ guards RAII)
//   🔹 Gestion de threads      : NkThread, NkThreadLocal, NkThreadPool
//   🔹 Patterns async          : NkFuture, NkPromise, NkScopedLock
//   🔹 Utilitaires             : Guards RAII, helpers de synchronisation
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NKThreading.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'en-tête principal de NKThreading : inclut toutes les primitives du module et les fonctions utilitaires
 * (Pause, GetHardwareConcurrency).
 * @ingroup ThreadingUtilities
 * @note Exemple compilé : Docs/exemples/System/NKThreading/module_threading.cpp (les fragments de
 * a_compiler/NKThreading.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NKThreading.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_H__
#define __NKENTSEU_THREADING_H__

// -------------------------------------------------------------------------
// SECTION 1 : CONFIGURATION ET MACROS DE BASE
// -------------------------------------------------------------------------
// Doit être inclus en premier : définit les macros d'export et de détection
// plateforme utilisées par tous les autres headers du module.
#include "NKThreading/NkThreadingApi.h"

// -------------------------------------------------------------------------
// SECTION 2 : PRIMITIVES DE SYNCHRONISATION DE BASE
// -------------------------------------------------------------------------
// Mutex standards pour l'exclusion mutuelle simple.
#include "NKThreading/NkMutex.h"

// Spin-lock haute performance pour sections critiques ultra-courtes.
#include "NKThreading/NkSpinLock.h"

// -------------------------------------------------------------------------
// SECTION 3 : SYNCHRONISATION AVANCÉE
// -------------------------------------------------------------------------
// Variables de condition pour l'attente efficace sur prédicats.
#include "NKThreading/NkConditionVariable.h"

// Sémaphores compteurs pour la gestion de pools de ressources.
#include "NKThreading/NkSemaphore.h"

// Mutex partagés (reader-writer) pour accès concurrent en lecture.
#include "NKThreading/NkSharedMutex.h"

// -------------------------------------------------------------------------
// SECTION 4 : SYNCHRONISATION DE PHASE ET ÉVÉNEMENTS
// -------------------------------------------------------------------------
// Barrière de synchronisation pour coordonner N threads sur un point de rendez-vous.
#include "NKThreading/Synchronization/NkBarrier.h"

// Latch de comptage pour attendre la completion de N tâches (usage unique).
#include "NKThreading/Synchronization/NkLatch.h"

// Événement de signalisation style Win32 (ManualReset/AutoReset).
#include "NKThreading/Synchronization/NkEvent.h"

// -------------------------------------------------------------------------
// SECTION 5 : VERROUS LECTEUR-RÉDACTEUR
// -------------------------------------------------------------------------
// Reader-writer lock optimisé pour lectures fréquentes / écritures rares.
#include "NKThreading/Synchronization/NkReaderWriterLock.h"

// -------------------------------------------------------------------------
// SECTION 6 : GESTION DE THREADS NATIFS
// -------------------------------------------------------------------------
// Wrapper C++ autour des threads natifs du système d'exploitation.
#include "NKThreading/NkThread.h"

// Stockage thread-local pour données isolées par thread.
#include "NKThreading/NkThreadLocal.h"

// -------------------------------------------------------------------------
// SECTION 7 : PATTERNS ASYNCHRONES ET PARALLÉLISME
// -------------------------------------------------------------------------
// Future/Promise pour la programmation async/await style.
#include "NKThreading/NkFuture.h"
#include "NKThreading/NkPromise.h"

// Thread pool avec work-stealing pour parallélisme automatique.
#include "NKThreading/NkThreadPool.h"

// -------------------------------------------------------------------------
// SECTION 8 : UTILITAIRES RAII ET HELPERS
// -------------------------------------------------------------------------
// Guards génériques pour gestion automatique des verrous (duck-typing).
#include "NKThreading/NkScopedLock.h"

// -------------------------------------------------------------------------
// SECTION 9 : ALIAS DE COMPATIBILITÉ LEGACY
// -------------------------------------------------------------------------
// Redirige les anciens namespaces vers les implémentations modernes.
// Nouveau code : utiliser directement nkentseu::threading::
#include "NKThreading/NkPromise.h"		  // Alias entseu::NkPromise/Future
#include "NKThreading/NkRecursiveMutex.h" // Alias entseu::NkRecursiveMutex
#include "NKThreading/NkSharedMutex.h"	  // Alias entseu::NkSharedMutex/Lock
#include "NKThreading/NkThreadLocal.h"	  // Alias entseu::NkThreadLocal

// (22/10/2026) L'EN-TETE PARAPLUIE ETAIT PERIME : il ne compilait sur AUCUNE plateforme (releve par l'epreuve
// des kits du 21/10 ; personne dans le depot ne l'incluait). Trois causes, corrigees ici et plus bas :
//   - GetHardwareConcurrency() appelle platform::NkGetLogicalCoreCount(), defini par NKPlatform/NkCPUFeatures.h,
//     qui n'etait pas inclus ;
//   - l'alias global NkSpinLock visait threading::NkSpinLock, alors que la classe vit dans nkentseu::memory ;
//   - sous Windows, winbase.h definit la macro obsolete « Yield() » (vide, heritee de Win16) : elle effacait
//     la declaration de threading::Yield() et de son alias global.
// Banc : NKThreading/tests/test_umbrella_header.cpp (n'inclut que cet en-tete et s'en sert).
#include "NKPlatform/NkCPUFeatures.h"
#if defined(Yield)
#undef Yield
#endif

// -------------------------------------------------------------------------
// SECTION 10 : NAMESPACE PRINCIPAL ET DOCUMENTATION
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : threading (API publique principale)
	// =====================================================================
	/**
	 * @namespace nkentseu::threading
	 * @brief Module de primitives de threading et synchronisation.
	 *
	 * Ce namespace regroupe toutes les APIs publiques pour :
	 * - La création et gestion de threads natifs (@ref NkThread)
	 * - La synchronisation entre threads (@ref NkMutex, @ref NkConditionVariable)
	 * - La synchronisation de phase (@ref NkBarrier, @ref NkLatch, @ref NkEvent)
	 * - L'accès concurrent lecteur-rédacteur (@ref NkReaderWriterLock)
	 * - Le parallélisme automatique (@ref NkThreadPool, @ref ParallelFor)
	 * - Les patterns asynchrones (@ref NkFuture, @ref NkPromise)
	 *
	 * @section threading_quickstart Guide de démarrage rapide
	 * @code
	 * #include <NKThreading/NKThreading.h>
	 * using namespace nkentseu::threading;
	 *
	 * // Exemple 1 : Mutex + RAII guard
	 * NkMutex mutex;
	 * int shared = 0;
	 * void SafeIncrement() {
	 *     NkScopedLock guard(mutex);
	 *     ++shared;  // Protégé
	 * }
	 *
	 * // Exemple 2 : Thread pool pour parallélisation
	 * NkThreadPool pool(4);  // 4 workers
	 * pool.ParallelFor(1000, [](size_t i) {
	 *     ProcessItem(i);
	 * }, 100);  // Chunks de 100
	 * pool.Join();  // Attendre la fin
	 *
	 * // Exemple 3 : Latch pour synchronisation de completion
	 * NkLatch latch(3);  // Attendre 3 tâches
	 * // ... threads appellent latch.CountDown() ...
	 * latch.Wait();  // Bloque jusqu'à completion
	 *
	 * // Exemple 4 : Reader-writer lock pour cache
	 * NkReaderWriterLock rwlock;
	 * void ReadCache() {
	 *     NkReadLock lock(rwlock);  // Multiple readers OK
	 *     // ... lecture ...
	 * }
	 * void WriteCache() {
	 *     NkWriteLock lock(rwlock);  // Exclusive access
	 *     // ... écriture ...
	 * }
	 * @endcode
	 *
	 * @section threading_components Composants disponibles
	 *
	 * ### Primitives de synchronisation de base
	 * | Classe | Usage recommandé | Performance | Thread-safety |
	 * |--------|-----------------|-------------|---------------|
	 * | @ref NkMutex | Sections critiques moyennes/longues (>1µs) | ⭐⭐⭐ | Exclusive |
	 * | @ref NkSpinLock | Sections ultra-courtes (<100 cycles) | ⭐⭐⭐⭐⭐ | Exclusive |
	 * | @ref NkRecursiveMutex | API imbriquées avec re-lock | ⭐⭐ | Exclusive + recursive |
	 *
	 * ### Synchronisation avancée
	 * | Classe | Usage recommandé | Performance | Particularité |
	 * |--------|-----------------|-------------|---------------|
	 * | @ref NkConditionVariable | Attente sur prédicat complexe | ⭐⭐⭐⭐ | Wait/Notify pattern |
	 * | @ref NkSemaphore | Pool de ressources limitées | ⭐⭐⭐ | Compteur avec limite |
	 * | @ref NkSharedMutex | Lecture fréquente, écriture rare | ⭐⭐⭐⭐ | Alias NkReaderWriterLock |
	 *
	 * ### Synchronisation de phase et événements
	 * | Classe | Usage recommandé | Réutilisable | Particularité |
	 * |--------|-----------------|--------------|---------------|
	 * | @ref NkBarrier | Synchronisation de phase itérative | ✅ Oui | Tous threads progressent ensemble |
	 * | @ref NkLatch | Attendre completion de N tâches | ❌ Non | Compteur décrémente à zéro |
	 * | @ref NkEvent | Signal booléen persistant/éphémère | ✅ Oui | ManualReset/AutoReset modes |
	 *
	 * ### Accès concurrent lecteur-rédacteur
	 * | Classe | Usage recommandé | Performance | Accès simultané |
	 * |--------|-----------------|-------------|-----------------|
	 * | @ref NkReaderWriterLock | Cache, config, données read-heavy | ⭐⭐⭐⭐ | Multiple readers OR single writer |
	 * | @ref NkReadLock | Guard RAII pour lecture | ⭐⭐⭐⭐⭐ | Partagé avec autres readers |
	 * | @ref NkWriteLock | Guard RAII pour écriture | ⭐⭐⭐ | Exclusif (exclut tous) |
	 *
	 * ### Gestion de threads
	 * | Classe | Usage recommandé | Note |
	 * |--------|-----------------|------|
	 * | @ref NkThread | Thread natif avec API C++ moderne | Wrapper pthread/Win32 |
	 * | @ref NkThreadLocal<T> | Données isolées par thread | Zero overhead sync |
	 * | @ref NkThreadPool | Parallélisme automatique de tâches | Work-stealing |
	 *
	 * ### Patterns asynchrones
	 * | Classe | Usage recommandé | Équivalent STL |
	 * |--------|-----------------|----------------|
	 * | @ref NkPromise<T> | Producteur de résultat async | std::promise |
	 * | @ref NkFuture<T> | Consommateur de résultat async | std::future |
	 * | @ref NkScopedLock<T> | Guard RAII générique | std::lock_guard |
	 *
	 * @section threading_best_practices Bonnes pratiques
	 * - ✅ Toujours utiliser les guards RAII (@ref NkScopedLock, @ref NkReadLock, @ref NkWriteLock)
	 * - ✅ Préférer @ref NkSpinLock pour sections <100 cycles, @ref NkMutex sinon
	 * - ✅ Utiliser @ref NkConditionVariable::WaitUntil avec prédicat pour éviter les spurious wakeups
	 * - ✅ Choisir un grainSize adapté dans @ref NkThreadPool::ParallelFor (100-1000 typiquement)
	 * - ✅ Ne jamais appeler Join() depuis le thread lui-même (deadlock garanti)
	 * - ✅ Utiliser @ref NkLatch pour synchronisation de completion, @ref NkBarrier pour phases itératives
	 * - ✅ Préférer @ref NkReadLock pour les lectures, @ref NkWriteLock uniquement pour modifications
	 * - ❌ Éviter les mutex réentrants sauf nécessité absolue (overhead 2-3x)
	 * - ❌ Ne pas utiliser thread-local pour la communication inter-threads (isolation garantie)
	 * - ❌ Ne pas garder un lock plus longtemps que nécessaire (minimiser la section critique)
	 * - ❌ Éviter les conversions read→write sur le même reader-writer lock (risque de deadlock)
	 *
	 * @section threading_thread_safety Thread-safety guarantees
	 * - Toutes les classes publiques sont thread-safe pour leurs opérations documentées
	 * - Les méthodes const peuvent être appelées simultanément depuis plusieurs threads
	 * - Les méthodes non-const nécessitent une synchronisation externe si appelées concurremment
	 * - Les guards RAII garantissent la libération même en cas d'exception
	 * - @ref NkReaderWriterLock permet lectures concurrentes mais écritures exclusives
	 *
	 * @section threading_platform_support Support multiplateforme
	 * - Windows : utilise SRWLock, CONDITION_VARIABLE, CreateThread, CRITICAL_SECTION
	 * - Linux/POSIX : utilise pthread_mutex, pthread_cond, pthread_create, pthread_rwlock
	 * - macOS/iOS : support natif via pthread avec adaptations spécifiques
	 * - Android : support via pthread avec optimisations Bionic
	 *
	 * @warning L'ordre d'inclusion de ce header est important : il inclut NkThreadingApi.h
	 * en premier pour définir les macros d'export. Ne pas inclure les headers individuels
	 * avant ce fichier pour éviter les conflits de définition.
	 */
	namespace threading {

		// -----------------------------------------------------------------
		// CONSTANTES ET CONFIGURATIONS GLOBALES DU MODULE
		// -----------------------------------------------------------------

		/**
		 * @brief Version majeure du module NKThreading.
		 * @note Incrémentée pour les changements incompatibles d'API.
		 */
		constexpr nk_uint32 kVersionMajor = 2;

		/**
		 * @brief Version mineure du module NKThreading.
		 * @note Incrémentée pour les nouvelles fonctionnalités rétro-compatibles.
		 */
		constexpr nk_uint32 kVersionMinor = 0;

		/**
		 * @brief Version de patch du module NKThreading.
		 * @note Incrémentée pour les corrections de bugs sans changement d'API.
		 */
		constexpr nk_uint32 kVersionPatch = 0;

		/**
		 * @brief Version complète encodée en hexadécimal (0xMMmmpp).
		 * @example 0x020000 = version 2.0.0
		 */
		constexpr nk_uint32 kVersionEncoded = (kVersionMajor << 16) | (kVersionMinor << 8) | kVersionPatch;

		/**
		 * @fn GetVersionString
		 * @brief Chaîne de version lisible pour logging/debugging.
		 * @return Chaîne formatée "M.m.p" (ex: "2.0.0").
		 */
		[[nodiscard]] inline const nk_char *GetVersionString() noexcept {
			return "2.0.0";
		}

		// -----------------------------------------------------------------
		// FONCTIONS UTILITAIRES GLOBALES (hors classes)
		// -----------------------------------------------------------------

		/**
		 * @fn Yield
		 * @brief Cède volontairement le temps CPU au scheduler.
		 * @note Utile dans les boucles d'attente active pour réduire la consommation CPU.
		 * @note Windows : SwitchToThread(), POSIX : sched_yield()
		 * @note Plus efficace qu'un sleep(0) car cède immédiatement le quantum restant.
		 */
		inline void Yield() noexcept {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			::SwitchToThread();
#else
			(void)::sched_yield();
#endif
		}

		/**
		 * @fn GetHardwareConcurrency
		 * @brief Récupère le nombre de cores logiques disponibles.
		 * @return Nombre de cores détectés (>= 1).
		 * @note Thread-safe : lecture de l'info système, pas d'état partagé.
		 * @note Utile pour configurer automatiquement NkThreadPool(0).
		 */
		[[nodiscard]] inline nk_uint32 GetHardwareConcurrency() noexcept {
			return platform::NkGetLogicalCoreCount();
		}

		/**
		 * @fn Pause
		 * @brief Pause instruction hint pour optimiser les boucles de spin.
		 * @note x86/x64 : PAUSE, ARM : YIELD, autres : fallback NOP.
		 * @note Réduit la contention mémoire et la consommation power pendant l'attente active.
		 * @note Utilisé en interne par NkSpinLock, exposé pour les implémentations custom.
		 */
		inline void Pause() noexcept {
#if defined(NKENTSEU_ARCH_X86) || defined(NKENTSEU_ARCH_X86_64)
			__builtin_ia32_pause();
#elif defined(NKENTSEU_ARCH_ARM) || defined(NKENTSEU_ARCH_ARM64)
			__asm__ __volatile__("yield" ::: "memory");
#endif
			// Fallback : rien sur les architectures non-supportées
		}

	} // namespace threading

	// -------------------------------------------------------------------------
	// ALIAS GLOBAUX DE COMPATIBILITÉ (namespace nkentseu::)
	// -------------------------------------------------------------------------
	// Ces alias permettent d'accéder aux types principaux depuis le namespace
	// parent sans qualification threading::, pour compatibilité avec le code legacy.
	// Nouveau code recommandé : utiliser nkentseu::threading:: directement.
	// =====================================================================

	/**
	 * @typedef NkMutex
	 * @brief Alias global pour NkMutex (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkMutex directement.
	 */
	using NkMutex = threading::NkMutex;

	/**
	 * @brief Alias global pour NkRecursiveMutex (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkRecursiveMutex directement.
	 */
	using NkRecursiveMutex = threading::NkRecursiveMutex;

	/**
	 * @brief Alias global pour NkSpinLock (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkSpinLock directement.
	 */
	// (22/10/2026) Alias retire, garde ici : il visait threading::NkSpinLock, qui n'existe pas ; et le nom
	// nkentseu::NkSpinLock est DEJA pris par une autre classe (NKCore/NkAtomic.h). Le verrou tournant de ce
	// module s'ecrit nkentseu::memory::NkSpinLock (NKThreading/NkSpinLock.h).
	// using NkSpinLock = threading::NkSpinLock;

	/**
	 * @typedef NkConditionVariable
	 * @brief Alias global pour NkConditionVariable (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkConditionVariable directement.
	 */
	using NkConditionVariable = threading::NkConditionVariable;

	/**
	 * @typedef NkSemaphore
	 * @brief Alias global pour NkSemaphore (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkSemaphore directement.
	 */
	using NkSemaphore = threading::NkSemaphore;

	/**
	 * @brief Alias global pour NkSharedMutex (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkSharedMutex directement.
	 */
	using NkSharedMutex = threading::NkSharedMutex;

	/**
	 * @typedef NkBarrier
	 * @brief Alias global pour NkBarrier (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkBarrier directement.
	 */
	using NkBarrier = threading::NkBarrier;

	/**
	 * @typedef NkLatch
	 * @brief Alias global pour NkLatch (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkLatch directement.
	 */
	using NkLatch = threading::NkLatch;

	/**
	 * @typedef NkEvent
	 * @brief Alias global pour NkEvent (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkEvent directement.
	 */
	using NkEvent = threading::NkEvent;

	/**
	 * @typedef NkReaderWriterLock
	 * @brief Alias global pour NkReaderWriterLock (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkReaderWriterLock directement.
	 */
	using NkReaderWriterLock = threading::NkReaderWriterLock;

	/**
	 * @typedef NkReadLock
	 * @brief Alias global pour NkReadLock (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkReadLock directement.
	 */
	using NkReadLock = threading::NkReadLock;

	/**
	 * @typedef NkWriteLock
	 * @brief Alias global pour NkWriteLock (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkWriteLock directement.
	 */
	using NkWriteLock = threading::NkWriteLock;

	/**
	 * @typedef NkThread
	 * @brief Alias global pour NkThread (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkThread directement.
	 */
	using NkThread = threading::NkThread;

	/**
	 * @typedef NkThreadLocal
	 * @brief Alias global template pour NkThreadLocal (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkThreadLocal<T> directement.
	 * @tparam T Type de la valeur stockée en thread-local.
	 */
	template <typename T> using NkThreadLocal = threading::NkThreadLocal<T>;

	/**
	 * @typedef NkThreadPool
	 * @brief Alias global pour NkThreadPool (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkThreadPool directement.
	 */
	using NkThreadPool = threading::NkThreadPool;

	/**
	 * @typedef Task
	 * @brief Alias global pour Task (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::Task directement.
	 */
	using NkTask = threading::NkTask;

	/**
	 * @typedef NkFuture
	 * @brief Alias global template pour NkFuture (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkFuture<T> directement.
	 * @tparam T Type de la valeur retournée par le future.
	 */
	template <typename T> using NkFuture = threading::NkFuture<T>;

	/**
	 * @typedef NkPromise
	 * @brief Alias global template pour NkPromise (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkPromise<T> directement.
	 * @tparam T Type de la valeur produite par le promise.
	 */
	template <typename T> using NkPromise = threading::NkPromise<T>;

	// (10/10/2026) nkentseu::NkScopedLock et nkentseu::NkLockGuard sont declares dans
	// NkScopedLock.h (inclus plus haut), et seulement la : un alias de modele ne peut pas etre
	// declare deux fois dans le meme espace de noms.
	//   template <typename TMutex> using NkScopedLock = threading::NkScopedLock<TMutex>;
	//   using NkLockGuard = threading::NkLockGuard;

	/**
	 * @fn Yield
	 * @brief Alias global pour Yield() (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::Yield() directement.
	 */
	inline void Yield() noexcept {
		threading::Yield();
	}

	/**
	 * @fn Pause
	 * @brief Alias global pour Pause() (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::Pause() directement.
	 */
	inline void Pause() noexcept {
		threading::Pause();
	}

	/**
	 * @fn GetHardwareConcurrency
	 * @brief Alias global pour GetHardwareConcurrency() (compatibilité legacy).
	 * @return Le nombre de fils matériels, comme threading::GetHardwareConcurrency().
	 * @deprecated Utiliser nkentseu::threading::GetHardwareConcurrency() directement.
	 */
	[[nodiscard]] inline nk_uint32 GetHardwareConcurrency() noexcept {
		return threading::GetHardwareConcurrency();
	}

} // namespace nkentseu

#endif // __NKENTSEU_THREADING_H__

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================