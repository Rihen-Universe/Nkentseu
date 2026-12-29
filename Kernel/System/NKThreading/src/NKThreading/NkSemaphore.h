// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkSemaphore.h
// =============================================================================
// Description :
//   Primitive de synchronisation de type sémaphore compteur pour la coordination
//   entre threads. Permet de contrôler l'accès concurrent à un pool de ressources.
//
// Caractéristiques :
//   - Sémaphore compteur avec limite supérieure configurable (maxCount)
//   - Opérations Acquire/TryAcquire/Release thread-safe
//   - Support timeout via TryAcquireFor() avec horloge monotone
//   - Implémentation portable basée sur NkMutex/NkConditionVariable
//   - Garantie noexcept sur toutes les opérations publiques
//
// Algorithmes implémentés :
//   - Acquire : attente bloquante avec boucle while sur condition variable
//   - TryAcquireFor : deadline absolue + boucle d'attente avec timeout
//   - Release : incrémentation atomique + notification des waiters
//   - Protection contre overflow : vérification mCount + count <= mMaxCount
//
// Types disponibles :
//   NkSemaphore : sémaphore compteur multiplateforme
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkSemaphore.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le sémaphore compteur : limite le nombre de fils qui entrent ensemble.
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/attendre.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/semaphore.cpp (les fragments de a_compiler/NkSemaphore.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkSemaphore.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_SEMAPHORE_H__
#define __NKENTSEU_THREADING_SEMAPHORE_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
#include "NKCore/NkTypes.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkThreadingApi.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : threading
	// =====================================================================
	namespace threading {

		/**
		 * @class NkSemaphore
		 * @brief Sémaphore compteur pour la synchronisation entre threads.
		 *
		 * Représentation interne :
		 *   - Compteur atomique protégé par NkMutex
		 *   - NkConditionVariable pour l'attente efficace des threads bloqués
		 *   - Limite supérieure (mMaxCount) pour éviter l'overflow du compteur
		 *
		 * Invariant de production :
		 *   - 0 <= mCount <= mMaxCount à tout instant
		 *   - Release() échoue si l'ajout dépasserait mMaxCount
		 *   - Acquire() bloque tant que mCount == 0
		 *
		 * Cas d'usage typiques :
		 *   - Pool de ressources limitées (connexions DB, buffers, workers)
		 *   - Contrôle de concurrence (max N threads dans une section)
		 *   - Synchronisation producteur-consommateur avec capacité bornée
		 *
		 * Différence vs NkMutex :
		 *   - NkMutex : exclusion mutuelle binaire (1 thread à la fois)
		 *   - NkSemaphore : accès concurrent limité à N threads (compteur)
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkSemaphore {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET DESTRUCTEUR
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : initialise le sémaphore avec un compteur initial.
				 * @param initialCount Valeur initiale du compteur (ressources disponibles).
				 * @param maxCount Valeur maximale du compteur (capacité totale).
				 * @note Si maxCount < initialCount, maxCount est ajusté à initialCount.
				 * @note Garantie noexcept : aucune allocation ni exception possible.
				 * @note initialCount = 0 : sémaphore initialement indisponible (barrière).
				 * @note maxCount = 0xFFFFFFFF : pas de limite pratique (sémaphore "infini").
				 */
				explicit NkSemaphore(nk_uint32 initialCount = 0u, nk_uint32 maxCount = 0xFFFFFFFFu) noexcept;

				/**
				 * @brief Destructeur : libère les ressources internes.
				 * @note Garantie noexcept : destruction toujours sûre.
				 * @note Les threads en attente sur Acquire() peuvent rester bloqués ;
				 *       il est de la responsabilité de l'appelant de les réveiller avant.
				 */
				~NkSemaphore() = default;

				// -------------------------------------------------------------
				// RÈGLES DE COPIE ET DÉPLACEMENT (INTERDITES)
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur de copie supprimé : sémaphore non-copiable.
				 * @note Un sémaphore représente une ressource système partagée unique.
				 */
				NkSemaphore(const NkSemaphore &) = delete;

				/** @brief Opérateur d'affectation supprimé : sémaphore non-affectable. */
				NkSemaphore &operator=(const NkSemaphore &) = delete;

				// -------------------------------------------------------------
				// API D'ACQUISITION (consommation de ressources)
				// -------------------------------------------------------------

				/**
				 * @fn Acquire
				 * @brief Acquiert une unité du sémaphore (bloquant).
				 * @note Bloque indéfiniment si mCount == 0 jusqu'à notification.
				 * @note Décrémente mCount de 1 après acquisition réussie.
				 * @warning Peut bloquer indéfiniment si personne n'appelle Release().
				 * @warning Appel récursif depuis le même thread = deadlock potentiel
				 *          si le thread détient déjà le mutex interne (rare mais possible).
				 */
				void Acquire() noexcept;

				/**
				 * @fn TryAcquire
				 * @brief Tente d'acquérir sans blocage.
				 * @return true si acquis (mCount > 0), false sinon.
				 * @note Retourne immédiatement dans tous les cas (non-bloquant).
				 * @note Utile pour les algorithmes lock-free avec fallback.
				 */
				[[nodiscard]] nk_bool TryAcquire() noexcept;

				/**
				 * @fn TryAcquireFor
				 * @brief Tente d'acquérir avec timeout maximal.
				 * @param milliseconds Durée d'attente maximale en millisecondes.
				 * @return true si acquis avant timeout, false sinon.
				 * @note Timeout relatif : compté depuis l'appel de la méthode.
				 * @note Précision dépend du scheduler OS (non garantie milliseconde).
				 */
				[[nodiscard]] nk_bool TryAcquireFor(nk_uint32 milliseconds) noexcept;

				// -------------------------------------------------------------
				// API DE LIBÉRATION (production de ressources)
				// -------------------------------------------------------------

				/**
				 * @fn Release
				 * @brief Libère une ou plusieurs unités du sémaphore.
				 * @param count Nombre d'unités à libérer (par défaut : 1).
				 * @return true si libération réussie, false si overflow détecté.
				 * @note Incrémente mCount de 'count' et notifie 'count' waiters.
				 * @note Échoue si mCount + count > mMaxCount (protection overflow).
				 * @note NotifyOne() appelé 'count' fois pour réveiller les waiters.
				 */
				[[nodiscard]] nk_bool Release(nk_uint32 count = 1u) noexcept;

				// -------------------------------------------------------------
				// REQUÊTES D'ÉTAT (const, thread-safe)
				// -------------------------------------------------------------

				/**
				 * @fn GetCount
				 * @brief Récupère la valeur courante du compteur.
				 * @return Nombre d'unités actuellement disponibles.
				 * @note Thread-safe : lecture protégée par mutex interne.
				 * @note Valeur potentiellement obsolète dès le retour (concurrence).
				 * @note Utile pour le debugging et les métriques, pas pour la logique.
				 */
				[[nodiscard]] nk_uint32 GetCount() const noexcept;

				/**
				 * @fn GetMaxCount
				 * @brief Récupère la capacité maximale du sémaphore.
				 * @return Valeur de mMaxCount fixée à la construction.
				 * @note Immutable après construction : pas de mutex requis.
				 * @note Utile pour valider les appels à Release() côté client.
				 */
				[[nodiscard]] nk_uint32 GetMaxCount() const noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (données internes)
				// -------------------------------------------------------------

				nk_uint32 mCount;			  ///< Compteur courant : ressources disponibles
				nk_uint32 mMaxCount;		  ///< Capacité maximale : limite supérieure du compteur
				mutable NkMutex mMutex;		  ///< Mutex pour protéger l'accès concurrent à mCount
				NkConditionVariable mCondVar; ///< Condition pour l'attente efficace des acquireurs
		};

	} // namespace threading
} // namespace nkentseu

#endif

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================