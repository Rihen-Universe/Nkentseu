/**
 * @file NkFuture.h
 * @brief Le résultat futur d'un calcul asynchrone (NkFuture) et sa promesse (NkPromise).
 * @details Implémentation du pattern Future/Promise pour la programmation asynchrone.
 *            Permet de découpler la production d'un résultat de sa consommation,
 *            avec support natif de l'attente bloquante, du timeout et des exceptions.
 *
 *          Caractéristiques :
 *            - Pattern producer/consumer thread-safe via NkMutex/NkConditionVariable
 *            - Support des types arbitraires via template (y compris void)
 *            - Sémantique de déplacement pour transfert efficace des résultats
 *            - Gestion des exceptions via handle opaque (NkExceptionHandle)
 *            - Partage d'état via NkSharedPtr pour copie sécurisée des futures
 *
 *          Algorithmes implémentés :
 *            - Wait/WaitFor : attente bloquante avec condition variable native
 *            - SetValue/SetException : notification atomique aux consommateurs
 *            - Get : accès au résultat avec vérification de disponibilité
 *            - IsReady : requête non-bloquante de l'état de complétion
 *
 *          Types disponibles :
 *            NkFuture<T>      : handle de lecture pour résultat asynchrone de type T
 *            NkPromise<T>     : handle d'écriture pour produire le résultat de type T
 *            NkFuture<void>   : spécialisation pour opérations sans valeur de retour
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/futurs.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/futur_pool.cpp (les fragments de a_compiler/NkFuture.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkFuture.md (trace des fragments)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_THREADING_FUTURE_H__
#define __NKENTSEU_THREADING_FUTURE_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
#include "NKCore/NkTypes.h"
#include "NKMemory/NkSharedPtr.h"
#include "NKThreading/NkThreadingApi.h"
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
		 * @typedef NkExceptionHandle
		 * @brief Handle d'exception opaque
		 *
		 * Représente une exception capturée de manière type-erased.
		 * Permet de transporter des exceptions entre threads sans dépendance
		 * à <exception> ou <std::exception_ptr> pour la portabilité.
		 */
		using NkExceptionHandle = void *;

		// -------------------------------------------------------------------------
		// FORWARD DECLARATION
		// -------------------------------------------------------------------------
		// NkPromise doit être déclaré avant NkFuture pour l'amitié template.
		template <typename T> class NkPromise;

		/**
		 * @class NkFuture
		 * @brief Handle de lecture pour un résultat asynchrone de type T.
		 *
		 * Représentation interne :
		 *   - État partagé (State) géré par NkSharedPtr pour référence counting
		 *   - Mutex pour protéger l'accès concurrent au résultat
		 *   - ConditionVariable pour l'attente efficace sans polling
		 *
		 * Invariant de production :
		 *   - Un futur ne peut être "satisfait" qu'une seule fois (SetValue/SetException)
		 *   - Après satisfaction, l'état est immutable et visible par tous les lecteurs
		 *   - La copie d'un NkFuture partage le même état sous-jacent (shallow copy)
		 *
		 * Sémantique d'accès :
		 *   - Get() : bloque si nécessaire, retourne const T& (pas de copie)
		 *   - IsReady() : requête non-bloquante, thread-safe
		 *   - Wait()/WaitFor() : attente bloquante avec/sans timeout
		 *
		 * Thread-safety :
		 *   - Lecture concurrente : multiple readers OK après IsReady()==true
		 *   - Écriture : seul le NkPromise associé peut appeler SetValue/SetException
		 *   - Mixte : Get() peut être appelé pendant que Set*() est en cours (bloquant)
		 */
		template <typename T = void> class NKENTSEU_THREADING_CLASS_EXPORT NkFuture {
			public:
				// -------------------------------------------------------------
				// TYPE ALIAS ET MÉTA-INFORMATIONS
				// -------------------------------------------------------------

				/**
				 * @typedef ValueType
				 * @brief Type de la valeur contenue dans ce futur.
				 */
				using ValueType = T;

				// -------------------------------------------------------------
				// CONSTRUCTEURS ET OPÉRATEURS SPÉCIAUX
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur par défaut : futur vide (non-associé).
				 * @note Un futur vide retourne false à IsReady() et bloque indéfiniment sur Get().
				 */
				NkFuture() noexcept = default;

				/**
				 * @brief Constructeur de copie : partage l'état sous-jacent.
				 * @note Les deux futures pointent vers le même résultat (shallow copy).
				 */
				NkFuture(const NkFuture &) = default;

				/**
				 * @fn operator=
				 * @brief Opérateur d'affectation par copie : partage l'état.
				 */
				NkFuture &operator=(const NkFuture &) = default;

				/**
				 * @brief Constructeur de déplacement : transfère la propriété.
				 * @note L'instance source devient vide après le déplacement.
				 */
				NkFuture(NkFuture &&) noexcept = default;

				/**
				 * @fn operator=
				 * @brief Opérateur d'affectation par déplacement.
				 */
				NkFuture &operator=(NkFuture &&) noexcept = default;

				/**
				 * @brief Destructeur : libère la référence sur l'état partagé.
				 * @note N'affecte pas les autres copies du même futur.
				 */
				~NkFuture() = default;

				// -------------------------------------------------------------
				// API D'ACCÈS AU RÉSULTAT
				// -------------------------------------------------------------

				/**
				 * @fn Get
				 * @brief Récupère le résultat (attente bloquante si nécessaire).
				 * @return Référence constante vers la valeur stockée.
				 * @note Bloque indéfiniment si le résultat n'est pas encore prêt.
				 * @note Retourne const T& : aucune copie de la valeur n'est effectuée.
				 * @warning Comportement indéfini si le futur est vide (mState == nullptr).
				 * @warning Si une exception a été définie via SetException(), le comportement
				 *          dépend de l'implémentation du consumer (à documenter par l'utilisateur).
				 */
				[[nodiscard]] const T &Get() const noexcept;

				/**
				 * @fn IsReady
				 * @brief Vérifie si le résultat est disponible sans bloquer.
				 * @return true si SetValue() ou SetException() a été appelé, false sinon.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @note Non-bloquant : retourne immédiatement dans tous les cas.
				 */
				[[nodiscard]] nk_bool IsReady() const noexcept;

				/**
				 * @fn Wait
				 * @brief Attend que le résultat soit prêt (sans timeout).
				 * @note Bloque le thread appelant jusqu'à notification ou erreur.
				 * @note Utilise NkConditionVariable pour une attente efficace (pas de polling).
				 * @warning Peut bloquer indéfiniment si personne n'appelle SetValue/SetException.
				 */
				void Wait() const noexcept;

				/**
				 * @fn WaitFor
				 * @brief Attend que le résultat soit prêt avec timeout maximal.
				 * @param milliseconds Durée d'attente maximale en millisecondes.
				 * @return true si le résultat est devenu prêt, false en cas de timeout.
				 * @note Timeout relatif : compté depuis l'appel de la méthode.
				 * @note Précision dépend du scheduler OS (non garantie milliseconde exacte).
				 */
				[[nodiscard]] nk_bool WaitFor(nk_uint32 milliseconds) const noexcept;

			private:
				// -------------------------------------------------------------
				// CLASSE INTERNE : State (partagée entre Future et Promise)
				// -------------------------------------------------------------
				// Contient le résultat, l'état de complétion et les primitives
				// de synchronisation. Partagée via NkSharedPtr pour référence counting.
				class State {
					public:
						/** @brief Constructeur : initialise les primitives de sync. */
						State() noexcept = default;

						// ---------------------------------------------------------
						// MEMBRES DONNÉES (protégés par Mutex)
						// ---------------------------------------------------------

						mutable NkMutex Mutex;				   ///< Mutex pour protéger l'accès concurrent
						mutable NkConditionVariable Cond;	   ///< Condition pour l'attente efficace
						T Value;							   ///< Valeur stockée (si T != void)
						NkExceptionHandle Exception = nullptr; ///< Handle d'exception (nullptr si succès)
						nk_bool Ready = false;				   ///< Flag de complétion : true si satisfait

					private:
						// Amis pour accès direct à l'état interne
						friend class NkFuture<T>;
						friend class NkPromise<T>;
				};

				// -------------------------------------------------------------
				// MEMBRES PRIVÉS DE NkFuture
				// -------------------------------------------------------------

				/**
				 * @brief Pointeur partagé vers l'état interne.
				 * @note nullptr si le futur est "vide" (non-associé à un promise).
				 */
				memory::NkSharedPtr<State> mState;

				// -------------------------------------------------------------
				// CLASSES AMIES
				// -------------------------------------------------------------

				/** @brief NkPromise<T> peut créer et initialiser l'état partagé. */
				friend class NkPromise<T>;
		};

		/**
		 * @class NkPromise
		 * @brief Handle d'écriture pour produire un résultat asynchrone de type T.
		 *
		 * Responsabilités :
		 *   - Créer l'état partagé (State) lors de la construction
		 *   - Fournir un NkFuture<T> associé via GetFuture()
		 *   - Notifier les consommateurs via SetValue() ou SetException()
		 *
		 * Invariant de production :
		 *   - SetValue/SetException ne peut être appelé qu'une seule fois
		 *   - Appels multiples = comportement indéfini (à éviter par l'utilisateur)
		 *   - Après notification, l'état devient immutable et visible par tous
		 *
		 * Sémantique de transfert :
		 *   - NkPromise est move-only : la responsabilité de satisfaction
		 *     est transférée, pas copiée, pour éviter les conflits
		 *   - Le NkFuture associé reste valide même après déplacement du promise
		 *
		 * Thread-safety :
		 *   - SetValue/SetException : thread-safe, notifie atomiquement les waiters
		 *   - GetFuture : peut être appelé avant ou après SetValue (retourne le même futur)
		 */
		template <typename T> class NKENTSEU_THREADING_CLASS_EXPORT NkPromise {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET OPÉRATEURS SPÉCIAUX
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : crée l'état partagé associé.
				 * @note Alloue un State via NkSharedPtr (allocation unique).
				 */
				NkPromise() noexcept;

				/**
				 * @brief Constructeur de copie supprimé : promise non-copiable.
				 * @note La responsabilité de satisfaction ne peut être dupliquée.
				 */
				NkPromise(const NkPromise &) = delete;

				/** @brief Opérateur d'affectation supprimé : promise non-affectable. */
				NkPromise &operator=(const NkPromise &) = delete;

				/**
				 * @brief Constructeur de déplacement : transfère la responsabilité.
				 * @note L'instance source devient vide (ne peut plus satisfaire).
				 */
				NkPromise(NkPromise &&) noexcept = default;

				/**
				 * @fn operator=
				 * @brief Opérateur d'affectation par déplacement.
				 */
				NkPromise &operator=(NkPromise &&) noexcept = default;

				/**
				 * @brief Destructeur : libère la référence sur l'état partagé.
				 * @note N'affecte pas les NkFuture déjà distribués.
				 */
				~NkPromise() = default;

				// -------------------------------------------------------------
				// API DE PRODUCTION DU RÉSULTAT
				// -------------------------------------------------------------

				/**
				 * @fn GetFuture
				 * @brief Récupère le futur associé à ce promise.
				 * @return NkFuture<T> partageant le même état interne.
				 * @note Peut être appelé multiple fois : retourne toujours le même futur.
				 * @note Le futur reste valide même après déplacement du promise.
				 */
				[[nodiscard]] NkFuture<T> GetFuture() const noexcept;

				/**
				 * @fn SetValue
				 * @brief Définit la valeur du résultat (copie).
				 * @param value Valeur à stocker (copiée dans l'état partagé).
				 * @note Notifie atomiquement tous les threads en attente via Cond.
				 * @warning Ne doit être appelé qu'une seule fois (UB si appelé plusieurs fois).
				 */
				void SetValue(const T &value) noexcept;

				/**
				 * @fn SetValue
				 * @brief Définit la valeur du résultat (déplacement).
				 * @param value Valeur à stocker (déplacée dans l'état partagé).
				 * @note Plus efficace que SetValue(const T&) pour les types coûteux.
				 * @warning Ne doit être appelé qu'une seule fois (UB si appelé plusieurs fois).
				 */
				void SetValue(T &&value) noexcept;

				/**
				 * @fn SetException
				 * @brief Définit une exception comme résultat.
				 * @param ex Handle opaque représentant l'exception capturée.
				 * @note Permet de propager des erreurs entre threads sans throw/catch.
				 * @warning Le consumer doit interpréter le handle via sa propre logique.
				 */
				void SetException(NkExceptionHandle ex) noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS
				// -------------------------------------------------------------

				/** @brief Pointeur partagé vers l'état interne (créé à la construction). */
				memory::NkSharedPtr<typename NkFuture<T>::State> mState;
		};

		// =====================================================================
		// SPÉCIALISATION : NkFuture<void>
		// =====================================================================
		// Spécialisation pour les opérations asynchrones sans valeur de retour.
		//
		// Différences vs NkFuture<T> :
		//   - Pas de méthode Get() (pas de valeur à récupérer)
		//   - L'état interne ne contient pas de membre Value
		//   - IsReady/Wait/WaitFor fonctionnent identiquement
		//
		// Cas d'usage typiques :
		//   - Synchronisation de fin de tâche (barrière implicite)
		//   - Signal de completion pour pipeline de traitement
		//   - Coordination de shutdown entre threads
		// =====================================================================
		template <> class NKENTSEU_THREADING_CLASS_EXPORT NkFuture<void> {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET OPÉRATEURS SPÉCIAUX
				// -------------------------------------------------------------

				/** @brief Constructeur par défaut : futur vide. */
				NkFuture() noexcept = default;

				// -------------------------------------------------------------
				// API D'ATTENTE (pas de Get() car pas de valeur)
				// -------------------------------------------------------------

				/**
				 * @brief Vérifie si l'opération est terminée.
				 * @return true si SetVoid()/SetException() a été appelé.
				 */
				[[nodiscard]] nk_bool IsReady() const noexcept;

				/** @brief Attend la completion (sans timeout). */
				void Wait() const noexcept;

				/**
				 * @brief Attend avec timeout maximal.
				 * @param milliseconds Durée d'attente en millisecondes.
				 * @return true si complété, false en cas de timeout.
				 */
				[[nodiscard]] nk_bool WaitFor(nk_uint32 milliseconds) const noexcept;

			private:
				// -------------------------------------------------------------
				// CLASSE INTERNE : State (sans valeur)
				// -------------------------------------------------------------
				class State {
					public:
						State() noexcept = default;

						mutable NkMutex Mutex;
						mutable NkConditionVariable Cond;
						NkExceptionHandle Exception = nullptr;
						nk_bool Ready = false;

					private:
						friend class NkFuture<void>;
						friend class NkPromise<void>;
				};

				// -------------------------------------------------------------
				// MEMBRES PRIVÉS
				// -------------------------------------------------------------
				memory::NkSharedPtr<State> mState;

				// -------------------------------------------------------------
				// CLASSES AMIES
				// -------------------------------------------------------------
				friend class NkPromise<void>;
		};

		// =====================================================================
		// SPÉCIALISATION : NkPromise<void> (21/10/2026)
		// =====================================================================
		// Le modèle général déclarait SetValue(const T &) : avec T = void, ce
		// « const void & » ne compile pas, donc NkPromise<void> n'existait pas,
		// alors que l'exemple 2 plus bas (et NkFuture<void>) l'utilisent :
		// « promise.SetValue(); ». Même contrat que NkPromise<T>, sans valeur.
		// =====================================================================
		template <> class NKENTSEU_THREADING_CLASS_EXPORT NkPromise<void> {
			public:
				/** @brief Constructeur : crée l'état partagé associé. */
				NkPromise() noexcept;

				/** @brief Copie supprimée : une seule promesse satisfait l'état. */
				NkPromise(const NkPromise &) = delete;
				/** @brief Affectation par copie supprimée. */
				NkPromise &operator=(const NkPromise &) = delete;
				/** @brief Déplacement : transfère la responsabilité ; la source devient vide. */
				NkPromise(NkPromise &&) noexcept = default;
				/** @brief Affectation par déplacement. */
				NkPromise &operator=(NkPromise &&) noexcept = default;
				/** @brief Destructeur : libère la référence sur l'état partagé. */
				~NkPromise() = default;

				/**
				 * @brief Récupère le futur associé (même état partagé).
				 * @return Un NkFuture<void> lié à cette promesse.
				 */
				[[nodiscard]] NkFuture<void> GetFuture() const noexcept;

				/** @brief Signale la fin de l'opération ; ignoré si déjà satisfaite. */
				void SetValue() noexcept;

				/**
				 * @brief Signale une erreur (handle opaque) ; ignoré si déjà satisfaite.
				 * @param ex Handle de l'erreur.
				 */
				void SetException(NkExceptionHandle ex) noexcept;

			private:
				memory::NkSharedPtr<NkFuture<void>::State> mState;
		};

	} // namespace threading
} // namespace nkentseu

// (21/10/2026) Le « #endif » de la garde d'inclusion était ici, AVANT les
// implémentations : sans « #pragma once », une seconde inclusion les aurait
// redéfinies. Il ferme maintenant le fichier.

// =============================================================================
// IMPLÉMENTATIONS TEMPLATE (dans le header car templates)
// =============================================================================

namespace nkentseu {
	namespace threading {

		// =====================================================================
		// IMPLÉMENTATION : NkFuture<T> (méthodes non-inline)
		// =====================================================================

		// ---------------------------------------------------------------------
		// Méthode : Get
		// ---------------------------------------------------------------------
		// Attend si nécessaire puis retourne une référence constante vers
		// la valeur stockée. Aucune copie n'est effectuée.
		//
		// Préconditions :
		//   - mState != nullptr (futur non-vide)
		//   - L'appelant accepte de bloquer si !IsReady()
		//
		// Postconditions :
		//   - Retourne const T& valide jusqu'à destruction du futur
		//   - Thread-safe : lecture concurrente OK après Ready == true
		// ---------------------------------------------------------------------
		template <typename T> inline const T &NkFuture<T>::Get() const noexcept {
			Wait();
			return mState->Value;
		}

		// ---------------------------------------------------------------------
		// Méthode : IsReady
		// ---------------------------------------------------------------------
		// Requiert le mutex pour lire Ready de manière thread-safe.
		// Retourne immédiatement sans bloquer.
		// ---------------------------------------------------------------------
		template <typename T> inline nk_bool NkFuture<T>::IsReady() const noexcept {
			if (!mState) {
				return false;
			}
			NkScopedLockMutex lock(mState->Mutex);
			return mState->Ready;
		}

		// ---------------------------------------------------------------------
		// Méthode : Wait
		// ---------------------------------------------------------------------
		// Bloque via NkConditionVariable jusqu'à ce que Ready == true.
		// Utilise WaitUntil avec prédicat pour gérer les spurious wakeups.
		// ---------------------------------------------------------------------
		template <typename T> inline void NkFuture<T>::Wait() const noexcept {
			if (!mState) {
				return;
			}
			NkScopedLockMutex lock(mState->Mutex);
			mState->Cond.WaitUntil(lock, [this]() {
				// Prédicat d'attente : vrai dès que le résultat est posé.
				return mState->Ready;
			});
		}

		// ---------------------------------------------------------------------
		// Méthode : WaitFor
		// ---------------------------------------------------------------------
		// Combine deadline absolue et prédicat pour un timeout robuste.
		// Retourne false si le délai expire avant que Ready ne devienne true.
		// ---------------------------------------------------------------------
		template <typename T> inline nk_bool NkFuture<T>::WaitFor(nk_uint32 milliseconds) const noexcept {
			if (!mState) {
				return false;
			}
			const nk_uint64 deadline = NkConditionVariable::GetMonotonicTimeMs() + static_cast<nk_uint64>(milliseconds);
			NkScopedLockMutex lock(mState->Mutex);
			return mState->Cond.WaitUntil(lock, deadline, [this]() {
				// Prédicat d'attente : vrai dès que le résultat est posé.
				return mState->Ready;
			});
		}

		// =====================================================================
		// IMPLÉMENTATION : NkPromise<T>
		// =====================================================================

		// ---------------------------------------------------------------------
		// Constructeur : création de l'état partagé
		// ---------------------------------------------------------------------
		template <typename T>
		inline NkPromise<T>::NkPromise() noexcept : mState(memory::NkMakeShared<typename NkFuture<T>::State>()) {
			// (21/10/2026) L'ancien appel (dans memory::, « MakeShared » suivi de
			// « Ptr ») n'existe pas : seul memory::NkMakeShared existe
			// (NKMemory/NkSharedPtr.h).
			// Initialisation des membres de State : Ready = false et
			// Exception = nullptr (initialiseurs de membres), Value construit
			// par défaut.
		}

		// ---------------------------------------------------------------------
		// Méthode : GetFuture
		// ---------------------------------------------------------------------
		// Retourne un NkFuture partageant le même pointeur d'état.
		// La copie du NkSharedPtr incrémente le compteur de références.
		// ---------------------------------------------------------------------
		template <typename T> inline NkFuture<T> NkPromise<T>::GetFuture() const noexcept {
			NkFuture<T> future;
			future.mState = mState;
			return future;
		}

		// ---------------------------------------------------------------------
		// Méthode : SetValue (copie)
		// ---------------------------------------------------------------------
		// Stocke la valeur par copie, marque l'état comme prêt, notifie les waiters.
		// Toutes les opérations sont protégées par le mutex pour atomicité.
		// ---------------------------------------------------------------------
		template <typename T> inline void NkPromise<T>::SetValue(const T &value) noexcept {
			if (!mState) {
				return;
			}
			NkScopedLockMutex lock(mState->Mutex);
			if (mState->Ready) {
				return; // Déjà satisfait : ignorer pour éviter UB
			}
			mState->Value = value;
			mState->Ready = true;
			mState->Cond.NotifyAll();
		}

		// ---------------------------------------------------------------------
		// Méthode : SetValue (déplacement)
		// ---------------------------------------------------------------------
		// Version optimisée pour les types move-only ou coûteux à copier.
		// Utilise std::move sémantique via transfert direct.
		// ---------------------------------------------------------------------
		template <typename T> inline void NkPromise<T>::SetValue(T &&value) noexcept {
			if (!mState) {
				return;
			}
			NkScopedLockMutex lock(mState->Mutex);
			if (mState->Ready) {
				return;
			}
			mState->Value = static_cast<T &&>(value);
			mState->Ready = true;
			mState->Cond.NotifyAll();
		}

		// ---------------------------------------------------------------------
		// Méthode : SetException
		// ---------------------------------------------------------------------
		// Stocke un handle d'exception opaque et notifie les consommateurs.
		// Le consumer doit interpréter le handle via sa propre logique métier.
		// ---------------------------------------------------------------------
		template <typename T> inline void NkPromise<T>::SetException(NkExceptionHandle ex) noexcept {
			if (!mState) {
				return;
			}
			NkScopedLockMutex lock(mState->Mutex);
			if (mState->Ready) {
				return;
			}
			mState->Exception = ex;
			mState->Ready = true;
			mState->Cond.NotifyAll();
		}

		// =====================================================================
		// IMPLÉMENTATION : NkFuture<void> (spécialisation)
		// =====================================================================

		// ---------------------------------------------------------------------
		// Méthode : IsReady (void specialization)
		// ---------------------------------------------------------------------
		inline nk_bool NkFuture<void>::IsReady() const noexcept {
			if (!mState) {
				return false;
			}
			NkScopedLockMutex lock(mState->Mutex);
			return mState->Ready;
		}

		// ---------------------------------------------------------------------
		// Méthode : Wait (void specialization)
		// ---------------------------------------------------------------------
		inline void NkFuture<void>::Wait() const noexcept {
			if (!mState) {
				return;
			}
			NkScopedLockMutex lock(mState->Mutex);
			mState->Cond.WaitUntil(lock, [this]() {
				// Prédicat d'attente : vrai dès que le résultat est posé.
				return mState->Ready;
			});
		}

		// ---------------------------------------------------------------------
		// Méthode : WaitFor (void specialization)
		// ---------------------------------------------------------------------
		inline nk_bool NkFuture<void>::WaitFor(nk_uint32 milliseconds) const noexcept {
			if (!mState) {
				return false;
			}
			const nk_uint64 deadline = NkConditionVariable::GetMonotonicTimeMs() + static_cast<nk_uint64>(milliseconds);
			NkScopedLockMutex lock(mState->Mutex);
			return mState->Cond.WaitUntil(lock, deadline, [this]() {
				// Prédicat d'attente : vrai dès que le résultat est posé.
				return mState->Ready;
			});
		}

		// =====================================================================
		// IMPLÉMENTATION : NkPromise<void> (spécialisation, 21/10/2026)
		// =====================================================================

		inline NkPromise<void>::NkPromise() noexcept : mState(memory::NkMakeShared<NkFuture<void>::State>()) {
		}

		inline NkFuture<void> NkPromise<void>::GetFuture() const noexcept {
			NkFuture<void> future;
			future.mState = mState;
			return future;
		}

		inline void NkPromise<void>::SetValue() noexcept {
			if (!mState) {
				return;
			}
			NkScopedLockMutex lock(mState->Mutex);
			if (mState->Ready) {
				return;
			}
			mState->Ready = true;
			mState->Cond.NotifyAll();
		}

		inline void NkPromise<void>::SetException(NkExceptionHandle ex) noexcept {
			if (!mState) {
				return;
			}
			NkScopedLockMutex lock(mState->Mutex);
			if (mState->Ready) {
				return;
			}
			mState->Exception = ex;
			mState->Ready = true;
			mState->Cond.NotifyAll();
		}

	} // namespace threading
} // namespace nkentseu

#endif // __NKENTSEU_THREADING_FUTURE_H__
