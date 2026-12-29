// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLatch.h
// =============================================================================
// Description :
//   Primitive de synchronisation de type CountDownLatch permettant à N threads
//   de signaler leur completion et à d'autres threads d'attendre que tous
//   aient terminé. Idéal pour la coordination d'initialisation ou de phase.
//
// Caractéristiques :
//   - Compteur décrémentation thread-safe avec notification automatique à zéro
//   - Support timeout : Wait(ms) avec horloge monotone pour précision
//   - Usage unique : contrairement à NkBarrier, ne peut être réinitialisé
//   - Décrémentation batch : CountDown(n) pour signaler plusieurs unités d'un coup
//   - Garantie noexcept sur toutes les opérations publiques
//
// Algorithmes implémentés :
//   - CountDown : décrémentation atomique + notification si compteur atteint zéro
//   - Wait : attente bloquante avec gestion des spurious wakeups via boucle while
//   - IsReady/GetCount : requêtes thread-safe de l'état courant
//
// Types disponibles :
//   NkLatch : latch à usage unique pour synchronisation de completion
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkLatch.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le loquet à compte à rebours : on attend que le compteur tombe à zéro.
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/attendre.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/loquet.cpp (les fragments de a_compiler/NkLatch.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkLatch.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_LATCH_H__
#define __NKENTSEU_THREADING_LATCH_H__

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
		 * @class NkLatch
		 * @brief Latch de comptage à usage unique pour synchronisation de completion.
		 *
		 * Représentation interne :
		 *   - mCount : compteur restant à décrémenter avant completion
		 *   - mMutex + mCondVar : primitives natives pour synchronisation thread-safe
		 *
		 * Invariant de production :
		 *   - mCount >= 0 à tout instant (jamais négatif)
		 *   - Une fois mCount == 0, il reste à zéro (latch irréversible)
		 *   - Tous les Wait() retournent immédiatement une fois le compteur à zéro
		 *
		 * Différence vs NkBarrier :
		 *   • NkLatch : usage unique, compteur décrémente, pas de réinitialisation
		 *   • NkBarrier : réutilisable, synchronisation de phase, gestion des itérations
		 *
		 * Cas d'usage typiques :
		 *   - Attendre que N tâches d'initialisation soient terminées avant de démarrer
		 *   - Synchroniser le début d'un traitement après collecte de données parallèles
		 *   - Coordonner la fin d'un batch de travaux avant agrégation des résultats
		 *   - Pattern "start gun" : plusieurs threads attendent un signal de départ unique
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkLatch {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET RÈGLES DE COPIE
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : initialise le latch avec un compteur initial.
				 * @param initialCount Nombre de signaux à recevoir avant completion (doit être > 0).
				 * @note Garantie noexcept : aucune allocation ni exception possible.
				 * @note NKENTSEU_ASSERT vérifie initialCount > 0 en mode debug.
				 * @note Le latch est immédiatement utilisable après construction.
				 */
				explicit NkLatch(nk_uint32 initialCount) noexcept;

				/**
				 * @brief Constructeur de copie supprimé : latch non-copiable.
				 * @note Un latch représente un point de synchronisation partagé unique.
				 */
				NkLatch(const NkLatch &) = delete;

				/** @brief Opérateur d'affectation supprimé : latch non-affectable. */
				NkLatch &operator=(const NkLatch &) = delete;

				// -------------------------------------------------------------
				// API DE DÉCRÉMENTATION (CountDown)
				// -------------------------------------------------------------

				/**
				 * @fn CountDown
				 * @brief Décrémente le compteur du latch d'une ou plusieurs unités.
				 * @param count Nombre d'unités à décrémenter (par défaut : 1).
				 * @note Si count >= mCount, le compteur est mis à zéro directement.
				 * @note Si le compteur atteint zéro, tous les threads en attente sont réveillés.
				 * @note Thread-safe : peut être appelé simultanément depuis plusieurs threads.
				 * @note Non-bloquant : retourne immédiatement après mise à jour.
				 * @warning Ne pas appeler avec count > mCount restant = comportement défini
				 *          (compteur clampé à zéro) mais potentiellement indicateur d'un bug logique.
				 */
				void CountDown(nk_uint32 count = 1) noexcept;

				// -------------------------------------------------------------
				// API D'ATTENTE (Wait/IsReady)
				// -------------------------------------------------------------

				/**
				 * @fn Wait
				 * @brief Attend que le compteur atteigne zéro.
				 * @param timeoutMs Durée d'attente maximale en millisecondes.
				 *        -1 = attente infinie (défaut), 0 = retour immédiat (polling).
				 * @return true si le compteur a atteint zéro, false en cas de timeout.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @note Bloquant : suspend le thread jusqu'à completion ou timeout.
				 * @note Une fois le compteur à zéro, tous les Wait() futurs retournent immédiatement.
				 */
				[[nodiscard]] nk_bool Wait(nk_int32 timeoutMs = -1) noexcept;

				/**
				 * @fn IsReady
				 * @brief Vérifie si le latch est prêt (compteur à zéro).
				 * @return true si mCount == 0, false sinon.
				 * @note Thread-safe : lecture protégée par mutex interne.
				 * @note Non-bloquant : retourne immédiatement dans tous les cas.
				 * @note La valeur peut changer immédiatement après le retour (concurrence).
				 */
				[[nodiscard]] nk_bool IsReady() const noexcept;

				/**
				 * @fn GetCount
				 * @brief Récupère la valeur courante du compteur.
				 * @return Nombre d'unités restantes avant completion.
				 * @note Thread-safe : lecture protégée par mutex interne.
				 * @note Utile pour le monitoring et le debugging, pas pour la logique de sync.
				 */
				[[nodiscard]] nk_uint32 GetCount() const noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (état interne du latch)
				// -------------------------------------------------------------

				nk_uint32 mCount;					  ///< Compteur restant à décrémenter avant completion
				mutable NkMutex mMutex;				  ///< Mutex pour protéger l'accès concurrent aux membres
				mutable NkConditionVariable mCondVar; ///< Condition variable pour l'attente efficace des threads
		};

	} // namespace threading
} // namespace nkentseu

#endif

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================