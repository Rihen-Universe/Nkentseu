// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkSpinLock.h
// =============================================================================
// Description :
//   Verrou à attente active (spin-lock) haute performance pour sections
//   critiques ultra-courtes. Optimisé pour faible contention et latence
//   déterministe sans appel système.
//
// Caractéristiques :
//   - Instructions PAUSE/YIELD pour réduire la consommation CPU pendant l'attente
//   - Backoff adaptatif : spin court puis yield OS en cas de contention élevée
//   - Alignement sur ligne de cache pour éviter le false sharing
//   - Opérations Lock/TryLock/Unlock garanties noexcept
//   - Compatible avec NkScopedSpinLock pour gestion RAII
//
// Algorithmes implémentés :
//   - Fast-path : Exchange atomique avec retour immédiat si lock libre
//   - Slow-path : boucle de spin avec PauseInstruction() + backoff exponentiel
//   - Release : Store avec mémoire order RELEASE pour visibilité immédiate
//
// Types disponibles :
//   NkSpinLock         : spin-lock optimisé pour sections <100 cycles
//   NkScopedSpinLock   : guard RAII move-only pour gestion automatique
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkSpinLock.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le verrou à attente active, pour les sections critiques très courtes.
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/verrous.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/verrou_actif.cpp (les fragments de a_compiler/NkSpinLock.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkSpinLock.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_SPINLOCK_H__
#define __NKENTSEU_THREADING_SPINLOCK_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"
#include "NKPlatform/NkCompilerDetect.h"
#include "NKThreading/NkThreadingApi.h"

// Inclusions système conditionnelles pour les primitives de yield
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include <windows.h>
#elif defined(NKENTSEU_PLATFORM_LINUX) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_MACOS) ||    \
	defined(NKENTSEU_PLATFORM_IOS)
#include <sched.h>
#endif

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : memory (primitives de bas niveau)
	// =====================================================================
	// Les primitives de synchronisation ultra-légères sont placées dans
	// nkentseu::memory car elles opèrent au niveau mémoire/atomique,
	// indépendamment des abstractions de threading de plus haut niveau.
	// =====================================================================
	namespace memory {

		/**
		 * @class NkSpinLock
		 * @brief Verrou à attente active optimisé pour sections critiques très courtes.
		 *
		 * Représentation interne :
		 *   - NkAtomicBool pour l'état de verrouillage (lock-free)
		 *   - Pas d'allocation dynamique, pas de syscall dans le fast-path
		 *   - Instructions CPU spécifiques (PAUSE/YIELD) pour l'efficacité
		 *
		 * Invariant de production :
		 *   - mLocked == true ⇔ un thread détient le verrou
		 *   - Seul le thread détenteur peut appeler Unlock()
		 *   - Après Unlock(), tout thread peut acquérir le lock
		 *
		 * Caractéristiques de performance :
		 *   - Acquisition (lock libre) : 3-5 cycles CPU
		 *   - Acquisition (contension modérée) : 50-200 cycles
		 *   - Acquisition (contension élevée) : 200-1000 cycles + yield OS
		 *   - Release : ~1 cycle CPU (store atomique)
		 *
		 * Utiliser pour :
		 *   - Sections critiques <100 cycles CPU (compteurs, flags, petits buffers)
		 *   - Code temps-réel où les syscalls sont interdits
		 *   - Structures lock-free comme building block
		 *
		 * Ne pas utiliser pour :
		 *   - Sections longues (>1µs) : préférer NkMutex (moins de waste CPU)
		 *   - Code avec I/O ou opérations bloquantes
		 *   - Cas où la contention est systématiquement élevée
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkSpinLock {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET DESTRUCTEUR
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur par défaut : initialise le lock à l'état déverrouillé.
				 * @note Garantie noexcept : aucune allocation ni exception possible.
				 * @note mLocked est initialisé à false via NkAtomicBool constructor.
				 */
				NkSpinLock() noexcept;

				/**
				 * @brief Destructeur : libération des ressources (aucune pour spin-lock).
				 * @note Garantie noexcept : destruction toujours sûre.
				 * @warning Ne pas détruire un spin-lock pendant qu'un thread l'attend.
				 */
				~NkSpinLock() = default;

				// -------------------------------------------------------------
				// RÈGLES DE COPIE ET DÉPLACEMENT (INTERDITES)
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur de copie supprimé : spin-lock non-copiable.
				 * @note Un verrou représente une ressource système unique.
				 */
				NkSpinLock(const NkSpinLock &) = delete;

				/** @brief Opérateur d'affectation supprimé : spin-lock non-affectable. */
				NkSpinLock &operator=(const NkSpinLock &) = delete;

				/**
				 * @brief Constructeur de déplacement supprimé : non-déplaçable.
				 * @note L'état atomique ne peut être transféré entre instances.
				 */
				NkSpinLock(NkSpinLock &&) = delete;

				/** @brief Opérateur de déplacement supprimé : non-déplaçable. */
				NkSpinLock &operator=(NkSpinLock &&) = delete;

				// -------------------------------------------------------------
				// API PRINCIPALE - LOCK/UNLOCK
				// -------------------------------------------------------------

				/**
				 * @fn Lock
				 * @brief Verrouille le spin-lock (attente active si nécessaire).
				 * @note Utilise un fast-path optimisé pour le cas lock libre.
				 * @note En cas de contention : boucle de spin avec PauseInstruction().
				 * @note Après contention élevée : ThreadYield() pour céder le CPU.
				 * @warning Peut consumer du CPU en boucle si contention prolongée.
				 * @warning Ne pas utiliser dans des sections critiques longues.
				 */
				void Lock() noexcept;

				/**
				 * @fn TryLock
				 * @brief Tente de verrouiller sans attente active.
				 * @return true si acquis immédiatement, false si déjà verrouillé.
				 * @note Retourne toujours immédiatement (non-bloquant).
				 * @note Utile pour les algorithmes lock-free avec fallback.
				 */
				[[nodiscard]] nk_bool TryLock() noexcept;

				/**
				 * @fn Unlock
				 * @brief Déverrouille le spin-lock.
				 * @warning Doit être appelé par le thread détenteur uniquement.
				 * @warning Appel sans Lock() préalable = comportement indéfini.
				 * @note Utilise un store avec mémoire order RELEASE pour visibilité.
				 */
				void Unlock() noexcept;

				/**
				 * @fn IsLocked
				 * @brief Vérifie l'état courant du verrou (non-bloquant).
				 * @return true si verrouillé, false si disponible.
				 * @note Lecture avec mémoire order RELAXED : valeur potentiellement obsolète.
				 * @note Utile pour le debugging et les métriques, pas pour la logique.
				 */
				[[nodiscard]] nk_bool IsLocked() const noexcept;

			private:
				// -------------------------------------------------------------
				// MÉTHODES UTILITAIRES INTERNES
				// -------------------------------------------------------------

				/**
				 * @brief Slow-path avec backoff adaptatif pour haute contention.
				 * @note Appelé uniquement quand le fast-path échoue (lock occupé).
				 * @note Stratégie : spin court avec PAUSE → yield OS si contention persiste.
				 */
				void LockSlow() noexcept;

				/**
				 * @brief Cède le temps CPU au scheduler (fallback haute contention).
				 * @note Windows : SwitchToThread(), POSIX : sched_yield().
				 * @note Réduit la consommation CPU mais augmente la latence d'acquisition.
				 */
				static void ThreadYield() noexcept;

				/**
				 * @brief Instruction CPU pause pour optimiser la boucle de spin.
				 * @note x86/x64 : PAUSE, ARM : YIELD, autres : fallback NOP.
				 * @note Réduit la contention sur le bus mémoire et la consommation power.
				 */
				static void PauseInstruction() noexcept;

				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (données internes)
				// -------------------------------------------------------------

				/**
				 * @brief État atomique du verrou : true = verrouillé, false = libre.
				 * @note Aligné sur ligne de cache via NkAtomicBool pour éviter false sharing.
				 */
				alignas(NKENTSEU_CACHE_LINE_SIZE) NkAtomicBool mLocked;
		};

		/**
		 * @class NkScopedSpinLock
		 * @brief Guard RAII pour la gestion automatique des spin-locks.
		 *
		 * Pattern Resource Acquisition Is Initialization :
		 *   - Acquisition du lock dans le constructeur (immédiate)
		 *   - Libération automatique dans le destructeur (garantie même en cas d'exception)
		 *   - Sémantique de déplacement pour transfert de propriété entre scopes
		 *
		 * Avantages :
		 *   - Prévention systématique des oublis d'Unlock()
		 *   - Code plus lisible : la portée du lock est visuellement délimitée
		 *   - Compatible avec early returns et multiples points de sortie
		 *
		 * Différence vs NkScopedLock (mutex) :
		 *   - NkScopedSpinLock : pour NkSpinLock (sections ultra-courtes)
		 *   - NkScopedLock    : pour NkMutex (sections moyennes/longues)
		 *   - Choisir en fonction de la durée estimée de la section critique
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkScopedSpinLock {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET DESTRUCTEUR (INLINE POUR PERFORMANCE)
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : verrouille immédiatement le spin-lock fourni.
				 * @param lock Référence vers le NkSpinLock à protéger.
				 * @note Garantie noexcept : Lock() ne lève pas d'exception.
				 * @note Le spin-lock est détenu dès la fin de cette ligne.
				 */
				explicit NkScopedSpinLock(NkSpinLock &lock) noexcept;

				/**
				 * @brief Destructeur : déverrouille le spin-lock si encore détenu.
				 * @note Garantie noexcept : Unlock() est toujours sûr.
				 * @note Appel automatique à la sortie de portée (même sur exception).
				 */
				~NkScopedSpinLock() noexcept;

				// -------------------------------------------------------------
				// SÉMANTIQUE DE DÉPLACEMENT (MOVE-ONLY)
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur de déplacement : transfère la propriété du lock.
				 * @param other Instance source dont la propriété est transférée.
				 * @note L'instance source devient invalide (mLock = nullptr).
				 * @note Le spin-lock reste verrouillé : la responsabilité est transférée.
				 */
				NkScopedSpinLock(NkScopedSpinLock &&other) noexcept;

				/**
				 * @fn operator=
				 * @brief Opérateur d'affectation par déplacement.
				 * @param other Instance source dont la propriété est transférée.
				 * @return Référence vers cette instance après transfert.
				 * @note Déverrouille l'ancien lock si nécessaire avant le transfert.
				 */
				NkScopedSpinLock &operator=(NkScopedSpinLock &&other) noexcept;

				// -------------------------------------------------------------
				// RÈGLES DE COPIE (INTERDITES)
				// -------------------------------------------------------------

				/** @brief Copie interdite : un lock ne peut pas être dupliqué. */
				NkScopedSpinLock(const NkScopedSpinLock &) = delete;

				/** @brief Affectation par copie interdite. */
				NkScopedSpinLock &operator=(const NkScopedSpinLock &) = delete;

				// -------------------------------------------------------------
				// MÉTHODES DE CONTRÔLE
				// -------------------------------------------------------------

				/**
				 * @fn Unlock
				 * @brief Libère manuellement le spin-lock avant la destruction du guard.
				 * @note Rend le guard inactif : le destructeur n'appellera pas Unlock().
				 * @warning À utiliser avec précaution : risque de fuite de verrou si mal géré.
				 */
				void Unlock() noexcept;

				/**
				 * @fn GetLock
				 * @brief Accède au spin-lock protégé par ce guard.
				 * @return Pointeur vers le lock, ou nullptr si le guard a été déplacé.
				 */
				[[nodiscard]] NkSpinLock *GetLock() noexcept;

				/**
				 * @fn GetLock
				 * @brief Accède au spin-lock protégé (version const).
				 * @return Pointeur const vers le lock, ou nullptr si déplacé.
				 */
				[[nodiscard]] const NkSpinLock *GetLock() const noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS
				// -------------------------------------------------------------

				/** @brief Pointeur vers le spin-lock géré (nullptr si guard déplacé/inactif). */
				NkSpinLock *mLock;
		};

	} // namespace memory
} // namespace nkentseu

#endif

// =============================================================================
// IMPLÉMENTATIONS INLINE (dans le header pour optimisation)
// =============================================================================

namespace nkentseu {
	namespace memory {

		// ---------------------------------------------------------------------
		// Constructeur : initialisation du lock à l'état déverrouillé
		// ---------------------------------------------------------------------
		inline NkSpinLock::NkSpinLock() noexcept : mLocked(false) {
			// NkAtomicBool constructor garantit l'initialisation à false
			// Pas d'allocation dynamique, pas de syscall : construction légère
		}

		// ---------------------------------------------------------------------
		// Méthode : Lock (avec fast-path optimisé)
		// ---------------------------------------------------------------------
		// Algorithme en deux phases :
		//   1. Fast-path : Exchange atomique avec retour immédiat si succès
		//      - Cas le plus probable : lock libre → acquisition en 3-5 cycles
		//   2. Slow-path : appel à LockSlow() si contention détectée
		//      - Boucle de spin avec PauseInstruction() pour efficacité CPU
		//      - Backoff adaptatif : yield OS après 32 spins pour contention élevée
		//
		// Mémoire ordering :
		//   - Exchange avec NK_MemoryOrder_Acquire : garantit que les lectures/écritures
		//     suivantes ne sont pas réordonnées avant l'acquisition du lock
		// ---------------------------------------------------------------------
		inline void NkSpinLock::Lock() noexcept {
			// Fast-path : tentative immédiate d'acquisition
			if (!mLocked.Exchange(true, NkMemoryOrder::NK_MemoryOrder_Acquire)) {
				return; // Succès : lock acquis sans contention
			}

			// Slow-path : contention détectée → délégation à LockSlow()
			LockSlow();
		}

		// ---------------------------------------------------------------------
		// Méthode : TryLock (tentative non-bloquante)
		// ---------------------------------------------------------------------
		// Comportement :
		//   - Exchange atomique avec NK_MemoryOrder_Acquire pour mémoire ordering
		//   - Retourne true si le lock était libre (Exchange retourne false)
		//   - Retourne false si le lock était déjà détenu (Exchange retourne true)
		//
		// Utilisation typique :
		//   - Algorithmes lock-free avec fallback sur autre stratégie
		//   - Polling avec backoff exponentiel pour éviter la contention
		//   - UI threads ou code temps-réel qui ne peuvent jamais bloquer
		// ---------------------------------------------------------------------
		inline nk_bool NkSpinLock::TryLock() noexcept {
			return !mLocked.Exchange(true, NkMemoryOrder::NK_MemoryOrder_Acquire);
		}

		// ---------------------------------------------------------------------
		// Méthode : Unlock (libération du verrou)
		// ---------------------------------------------------------------------
		// Comportement :
		//   - Store atomique avec NK_MemoryOrder_Release pour mémoire ordering
		//   - Garantit que toutes les écritures précédentes dans la section
		//     critique sont visibles aux autres threads avant la libération
		//
		// Préconditions (non vérifiées en release pour la performance) :
		//   - Le thread appelant doit détenir le verrou
		//   - Appel sans Lock() préalable = comportement indéfini
		// ---------------------------------------------------------------------
		inline void NkSpinLock::Unlock() noexcept {
			mLocked.Store(false, NkMemoryOrder::NK_MemoryOrder_Release);
		}

		// ---------------------------------------------------------------------
		// Méthode : IsLocked (requête d'état non-bloquante)
		// ---------------------------------------------------------------------
		// Retourne l'état courant de mLocked avec mémoire order RELAXED.
		//
		// Avertissement de concurrence :
		//   - La valeur retournée peut être obsolète dès le retour de la méthode
		//   - Ne pas utiliser pour prendre des décisions de synchronisation
		//   - Utile pour : debugging, métriques, assertions en test, logging
		//
		// Thread-safety :
		//   - Lecture atomique : pas de data race
		//   - Mais pas d'atomicité avec d'autres opérations : valeur "instantanée"
		// ---------------------------------------------------------------------
		inline nk_bool NkSpinLock::IsLocked() const noexcept {
			return mLocked.Load(NkMemoryOrder::NK_MemoryOrder_Relaxed);
		}

		// ---------------------------------------------------------------------
		// Méthode privée : PauseInstruction (optimisation CPU)
		// ---------------------------------------------------------------------
		// Émet une instruction hint au CPU pour optimiser la boucle de spin.
		//
		// Effets :
		//   - Réduit la contention sur le bus mémoire entre cores
		//   - Diminue la consommation power pendant l'attente active
		//   - Améliore les performances en environnement multi-threadé
		//
		// Support par architecture :
		//   - x86/x64 : __builtin_ia32_pause() → instruction PAUSE
		//   - ARM/ARM64 : asm volatile("yield") → instruction YIELD
		//   - Autres : fallback sans instruction (moins optimal mais portable)
		// ---------------------------------------------------------------------
		inline void NkSpinLock::PauseInstruction() noexcept {
#if defined(NKENTSEU_ARCH_X86) || defined(NKENTSEU_ARCH_X86_64)
			__builtin_ia32_pause();
#elif defined(NKENTSEU_ARCH_ARM) || defined(NKENTSEU_ARCH_ARM64)
			__asm__ __volatile__("yield" ::: "memory");
#else
			// Fallback portable : aucune instruction spécifique
			// Moins optimal mais fonctionne sur toutes les architectures
#endif
		}

		// ---------------------------------------------------------------------
		// Méthode privée : ThreadYield (fallback haute contention)
		// ---------------------------------------------------------------------
		// Cède volontairement le temps CPU au scheduler OS.
		//
		// Utilisation :
		//   - Appelé dans LockSlow() après 32 spins sans succès
		//   - Réduit la consommation CPU mais augmente la latence d'acquisition
		//   - Trade-off acceptable pour éviter de "brûler" le CPU en contention élevée
		//
		// Support par plateforme :
		//   - Windows : ::SwitchToThread() → cède le quantum restant
		//   - POSIX   : ::sched_yield() → place le thread en fin de file d'exécution
		// ---------------------------------------------------------------------
		inline void NkSpinLock::ThreadYield() noexcept {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			::SwitchToThread();
#elif defined(NKENTSEU_PLATFORM_LINUX) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_MACOS) ||    \
	defined(NKENTSEU_PLATFORM_IOS)
			(void)::sched_yield();
#endif
		}

		// =====================================================================
		// IMPLÉMENTATION : NkScopedSpinLock (méthodes inline critiques)
		// =====================================================================
		// Ces méthodes sont définies inline dans le header pour permettre
		// l'optimisation par le compilateur et éviter l'overhead d'appel de
		// fonction pour des opérations fréquentes dans les boucles critiques.

		// ---------------------------------------------------------------------
		// Constructeur : acquisition immédiate du lock
		// ---------------------------------------------------------------------
		inline NkScopedSpinLock::NkScopedSpinLock(NkSpinLock &lock) noexcept : mLock(&lock) {
			mLock->Lock();
		}

		// ---------------------------------------------------------------------
		// Destructeur : libération automatique si encore détenu
		// ---------------------------------------------------------------------
		inline NkScopedSpinLock::~NkScopedSpinLock() noexcept {
			if (mLock != nullptr) {
				mLock->Unlock();
			}
		}

		// ---------------------------------------------------------------------
		// Constructeur de déplacement : transfert de propriété
		// ---------------------------------------------------------------------
		inline NkScopedSpinLock::NkScopedSpinLock(NkScopedSpinLock &&other) noexcept : mLock(other.mLock) {
			other.mLock = nullptr;
		}

		// ---------------------------------------------------------------------
		// Opérateur de déplacement : transfert avec nettoyage préalable
		// ---------------------------------------------------------------------
		inline NkScopedSpinLock &NkScopedSpinLock::operator=(NkScopedSpinLock &&other) noexcept {
			if (this != &other) {
				if (mLock != nullptr) {
					mLock->Unlock();
				}
				mLock = other.mLock;
				other.mLock = nullptr;
			}
			return *this;
		}

		// ---------------------------------------------------------------------
		// Méthode : Unlock manuel avec invalidation du guard
		// ---------------------------------------------------------------------
		inline void NkScopedSpinLock::Unlock() noexcept {
			if (mLock != nullptr) {
				mLock->Unlock();
				mLock = nullptr;
			}
		}

		// ---------------------------------------------------------------------
		// Accesseur : GetLock (version mutable)
		// ---------------------------------------------------------------------
		inline NkSpinLock *NkScopedSpinLock::GetLock() noexcept {
			return mLock;
		}

		// ---------------------------------------------------------------------
		// Accesseur : GetLock (version const)
		// ---------------------------------------------------------------------
		inline const NkSpinLock *NkScopedSpinLock::GetLock() const noexcept {
			return mLock;
		}

	} // namespace memory
} // namespace nkentseu

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================