// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkEvent.h
// =============================================================================
// Description :
//   Primitive de synchronisation de style Win32 permettant de signaler
//   un événement entre threads. Supporte les modes ManualReset et AutoReset
//   pour une flexibilité d'utilisation maximale.
//
// Caractéristiques :
//   - Deux modes : ManualReset (signal persistant) ou AutoReset (signal consommé)
//   - Timeout supporté : Wait(ms) avec horloge monotone pour précision
//   - Pulse() : signal éphémère pour réveiller les waiters actuels uniquement
//   - Thread-safe : toutes les opérations protégées par mutex + condition variable
//   - Garantie noexcept sur toutes les opérations publiques
//
// Algorithmes implémentés :
//   - Set/Reset : modification atomique de l'état signalé avec notification
//   - Wait : attente avec gestion des spurious wakeups via génération de pulse
//   - Pulse : signal temporaire qui ne réveille que les threads déjà en attente
//
// Types disponibles :
//   NkEvent : événement de synchronisation multiplateforme
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkEvent.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'événement à signaler (réarmement manuel ou automatique), à la manière de Win32.
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/attendre.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/evenement.cpp (les fragments de a_compiler/NkEvent.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkEvent.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_EVENT_H__
#define __NKENTSEU_THREADING_EVENT_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
#include "NKCore/NkTypes.h"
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
		 * @class NkEvent
		 * @brief Événement de synchronisation inspiré du modèle Win32.
		 *
		 * Représentation interne :
		 *   - mSignaled : état booléen indiquant si l'événement est signalé
		 *   - mManualReset : mode de fonctionnement (persistant vs consommé)
		 *   - mWaiters : compteur de threads actuellement en attente
		 *   - mPulseGeneration : compteur pour distinguer les signaux Pulse() successifs
		 *   - mMutex + mCondVar : primitives natives pour la synchronisation
		 *
		 * Modes de fonctionnement :
		 *   • ManualReset (true) :
		 *     - Set() signale l'événement de manière persistante
		 *     - Tous les Wait() actuels et futurs retournent immédiatement jusqu'à Reset()
		 *     - Utile pour les flags de shutdown, d'initialisation, etc.
		 *
		 *   • AutoReset (false, défaut) :
		 *     - Set() signale l'événement mais le reset automatiquement après un Wait()
		 *     - Seul un thread en attente est réveillé par Set() (NotifyOne)
		 *     - Utile pour la signalisation un-à-un ou le handoff de ressources
		 *
		 * Cas d'usage typiques :
		 *   - Signal de shutdown gracieux entre threads
		 *   - Notification de completion d'une tâche asynchrone
		 *   - Coordination producteur-consommateur avec signal explicite
		 *   - Démarrage/arrêt contrôlé de sous-systèmes
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkEvent {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET RÈGLES DE COPIE
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : initialise l'événement avec mode et état initial.
				 * @param manualReset true = mode ManualReset, false = mode AutoReset (défaut).
				 * @param initialState true = événement initialement signalé, false = non-signalé.
				 * @note Garantie noexcept : aucune allocation ni exception possible.
				 * @note En mode AutoReset, un Wait() consommera le signal initial si initialState=true.
				 */
				explicit NkEvent(nk_bool manualReset = false, nk_bool initialState = false) noexcept;

				/**
				 * @brief Constructeur de copie supprimé : événement non-copiable.
				 * @note Un événement représente un état de signalisation partagé unique.
				 */
				NkEvent(const NkEvent &) = delete;

				/** @brief Opérateur d'affectation supprimé : événement non-affectable. */
				NkEvent &operator=(const NkEvent &) = delete;

				// -------------------------------------------------------------
				// API DE SIGNALISATION (Set/Reset/Pulse)
				// -------------------------------------------------------------

				/**
				 * @fn Set
				 * @brief Signale l'événement : réveille les threads en attente.
				 * @note Mode ManualReset : le signal persiste jusqu'à un Reset() explicite.
				 * @note Mode AutoReset : le signal est consommé par le premier Wait() qui retourne.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @note Non-bloquant : retourne immédiatement après la notification.
				 */
				void Set() noexcept;

				/**
				 * @fn Reset
				 * @brief Remet l'événement à l'état non-signalé.
				 * @note En mode ManualReset : annule l'effet d'un Set() précédent.
				 * @note En mode AutoReset : généralement inutile car le reset est automatique.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @note Non-bloquant : retourne immédiatement.
				 */
				void Reset() noexcept;

				/**
				 * @fn Pulse
				 * @brief Pulse : signale puis reset immédiatement l'événement.
				 * @note Réveille uniquement les threads déjà en attente au moment de l'appel.
				 * @note Les Wait() appelés après Pulse() ne seront pas affectés (signal éphémère).
				 * @note Utile pour les notifications "fire-and-forget" sans persistance.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 */
				void Pulse() noexcept;

				// -------------------------------------------------------------
				// API D'ATTENTE (Wait/IsSignaled)
				// -------------------------------------------------------------

				/**
				 * @fn Wait
				 * @brief Attend que l'événement soit signalé.
				 * @param timeoutMs Durée d'attente maximale en millisecondes.
				 *        -1 = attente infinie (défaut), 0 = retour immédiat (polling).
				 * @return true si l'événement était signalé, false en cas de timeout.
				 * @note Mode AutoReset : consomme le signal (reset automatique après retour true).
				 * @note Mode ManualReset : ne consomme pas le signal (d'autres Wait() retournent aussi true).
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @note Bloquant : suspend le thread jusqu'à signal ou timeout.
				 */
				[[nodiscard]] nk_bool Wait(nk_int32 timeoutMs = -1) noexcept;

				/**
				 * @fn IsSignaled
				 * @brief Vérifie l'état courant de l'événement sans attendre.
				 * @return true si l'événement est signalé, false sinon.
				 * @note Non-bloquant : retourne immédiatement dans tous les cas.
				 * @note La valeur peut changer immédiatement après le retour (concurrence).
				 * @note Utile pour le polling ou le debugging, pas pour la synchronisation critique.
				 */
				[[nodiscard]] nk_bool IsSignaled() const noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (état interne de l'événement)
				// -------------------------------------------------------------

				nk_bool mManualReset;				  ///< Mode de fonctionnement : true=ManualReset, false=AutoReset
				nk_bool mSignaled;					  ///< État courant : true=signalé, false=non-signalé
				nk_uint32 mWaiters;					  ///< Nombre de threads actuellement en attente sur cet événement
				nk_uint64 mPulseGeneration;			  ///< Compteur de génération pour distinguer les Pulse() successifs
				mutable NkMutex mMutex;				  ///< Mutex pour protéger l'accès concurrent aux membres
				mutable NkConditionVariable mCondVar; ///< Condition variable pour l'attente efficace
		};

	} // namespace threading
} // namespace nkentseu

#endif

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================