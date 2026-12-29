// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkBarrier.h
// =============================================================================
// Description :
//   Primitive de synchronisation de type barrière pour coordonner N threads
//   sur un point de rendez-vous commun. Tous les threads appelant Wait()
//   bloquent jusqu'à ce que le nombre configuré de threads ait atteint la barrière.
//
// Caractéristiques :
//   - Synchronisation de phase : tous les threads progressent ensemble
//   - Réutilisable : Reset() ou nouvelle phase automatique après completion
//   - Thread-safe : protection par mutex + condition variable natives
//   - Retour d'information : le dernier thread arrive reçoit true pour actions post-sync
//   - Garantie noexcept sur toutes les opérations publiques
//
// Algorithmes implémentés :
//   - Wait() : comptage des arrivées + notification via condition variable
//   - Gestion des phases : mCurrentPhase incrémente pour distinguer les itérations
//   - Reset() : réinitialisation forcée pour réutilisation immédiate
//
// Types disponibles :
//   NkBarrier : barrière réutilisable pour synchronisation de N threads
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkBarrier.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La barrière : N fils s'attendent avant de passer ensemble à l'étape suivante.
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/attendre.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/barriere.cpp (les fragments de a_compiler/NkBarrier.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkBarrier.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_BARRIER_H__
#define __NKENTSEU_THREADING_BARRIER_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
#include "NKCore/NkTypes.h"
#include "NKCore/Assert/NkAssert.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkConditionVariable.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : threading
	// =====================================================================
	namespace threading {

		/**
		 * @class NkBarrier
		 * @brief Barrière de synchronisation pour coordonner l'avancement de N threads.
		 *
		 * Représentation interne :
		 *   - mCount : nombre de threads ayant atteint la barrière dans la phase courante
		 *   - mCurrentPhase : identifiant de phase pour distinguer les itérations successives
		 *   - mMutex + mCondVar : primitives de synchronisation natives
		 *
		 * Invariant de production :
		 *   - 0 <= mCount <= mNumThreads à tout instant
		 *   - mCurrentPhase incrémente monotone à chaque completion de barrière
		 *   - Après Wait() retour, tous les threads ont atteint le point de sync
		 *
		 * Modèle d'utilisation typique :
		 *   // Phase 1 : tous les threads préparent des données
		 *   PrepareData();
		 *   barrier.Wait();  // Attendre que tous aient fini la préparation
		 *
		 *   // Phase 2 : tous les threads consomment les données préparées
		 *   ConsumeData();
		 *   barrier.Wait();  // Synchroniser avant la phase suivante
		 *
		 * Cas d'usage :
		 *   - Simulation parallèle avec étapes synchronisées (time-stepping)
		 *   - Pipeline de traitement avec barrières entre les stages
		 *   - Tests parallèles nécessitant un démarrage simultané
		 *   - Algorithmes BSP (Bulk Synchronous Parallel)
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkBarrier {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET RÈGLES DE COPIE
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : initialise la barrière pour N threads.
				 * @param numThreads Nombre de threads à synchroniser (doit être > 0).
				 * @note Garantie noexcept : aucune allocation ni exception possible.
				 * @note NKENTSEU_ASSERT vérifie numThreads > 0 en mode debug.
				 * @note La barrière est immédiatement utilisable après construction.
				 */
				explicit NkBarrier(nk_uint32 numThreads) noexcept;

				/**
				 * @brief Constructeur de copie supprimé : barrière non-copiable.
				 * @note Une barrière représente un point de sync partagé unique.
				 */
				NkBarrier(const NkBarrier &) = delete;

				/** @brief Opérateur d'affectation supprimé : barrière non-affectable. */
				NkBarrier &operator=(const NkBarrier &) = delete;

				// -------------------------------------------------------------
				// API DE SYNCHRONISATION
				// -------------------------------------------------------------

				/**
				 * @fn Wait
				 * @brief Attend que tous les threads atteignent la barrière.
				 * @return true pour le dernier thread arrivé, false pour les autres.
				 * @note Le thread qui reçoit true peut effectuer des actions post-sync
				 *       (ex: agrégation de résultats, lancement de la phase suivante).
				 * @note Thread-safe : peut être appelé simultanément par tous les threads.
				 * @note Bloquant : le thread est suspendu jusqu'à completion de la phase.
				 * @warning Ne pas appeler avec un nombre de threads différent de celui
				 *          configuré au constructeur = deadlock garanti.
				 */
				[[nodiscard]] nk_bool Wait() noexcept;

				/**
				 * @fn Reset
				 * @brief Réinitialise la barrière pour une nouvelle itération.
				 * @note Force la completion de la phase courante même si mCount < mNumThreads.
				 * @note Notifie tous les threads en attente pour qu'ils reprennent l'exécution.
				 * @note Utile pour aborter une synchronisation ou forcer l'avancement.
				 * @warning Peut causer des threads à reprendre avec des données incomplètes :
				 *          utiliser uniquement quand la cohérence des données est garantie.
				 */
				void Reset() noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (état interne de la barrière)
				// -------------------------------------------------------------

				nk_uint32 mNumThreads;	 ///< Nombre de threads à synchroniser (fixe)
				nk_uint32 mCurrentPhase; ///< Identifiant de phase courante (incrémente à chaque completion)
				nk_uint32 mCount;		 ///< Nombre de threads ayant atteint la barrière dans la phase courante
				mutable NkMutex mMutex;	 ///< Mutex pour protéger l'accès concurrent aux membres
				mutable NkConditionVariable mCondVar; ///< Condition variable pour l'attente efficace des threads
		};

	} // namespace threading
} // namespace nkentseu

#endif

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================