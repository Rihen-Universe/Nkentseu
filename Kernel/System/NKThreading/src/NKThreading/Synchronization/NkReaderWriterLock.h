// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkReaderWriterLock.h
// =============================================================================
// Description :
//   Verrou lecteur-rédacteur optimisé pour les scénarios avec forte proportion
//   de lectures. Permet à plusieurs lecteurs d'accéder simultanément aux
//   données, tandis que les écritures obtiennent un accès exclusif.
//
// Caractéristiques :
//   - Lectures concurrentes : multiples NkReadLock peuvent être détenus simultanément
//   - Écritures exclusives : un seul NkWriteLock à la fois, exclut tous les lecteurs
//   - Prévention de starvation : les writers en attente bloquent les nouveaux readers
//   - Guards RAII : NkReadLock et NkWriteLock pour gestion automatique des verrous
//   - Garantie noexcept sur toutes les opérations publiques
//
// Algorithmes implémentés :
//   - LockRead : acquisition partagée si aucun writer actif ou en attente
//   - LockWrite : acquisition exclusive après attente que tous les readers terminent
//   - TryLock* : tentatives non-bloquantes pour fallback rapide
//   - Notification : réveil sélectif des waiters selon le type de verrou libéré
//
// Types disponibles :
//   NkReaderWriterLock : verrou lecteur-rédacteur principal
//   NkReadLock         : guard RAII pour verrouillage en lecture
//   NkWriteLock        : guard RAII pour verrouillage en écriture
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkReaderWriterLock.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le verrou lecteur-rédacteur : plusieurs lecteurs ensemble, ou un seul rédacteur.
 * @ingroup ThreadingPrimitives
 * @note Exemple compilé : Docs/exemples/System/NKThreading/lecture_ecriture.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/lecteurs_ecrivain.cpp (les fragments de
 * a_compiler/NkReaderWriterLock.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkReaderWriterLock.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_READERWRITERLOCK_H__
#define __NKENTSEU_THREADING_READERWRITERLOCK_H__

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
		 * @class NkReaderWriterLock
		 * @brief Verrou lecteur-rédacteur pour accès concurrent optimisé.
		 *
		 * Représentation interne :
		 *   - mReaders : nombre de lecteurs actuellement détenteurs du verrou
		 *   - mWriters : nombre d'écrivains actifs (0 ou 1 par invariant)
		 *   - mWritersWaiting : nombre d'écrivains en attente (pour prévention de starvation)
		 *   - mMutex : mutex interne pour protéger l'accès aux compteurs
		 *   - mReadCondVar / mWriteCondVar : conditions variables pour attente sélective
		 *
		 * Invariants de production :
		 *   - Si mWriters == 1, alors mReaders == 0 et mWritersWaiting == 0 (exclusivité)
		 *   - Si mWritersWaiting > 0, les nouveaux LockRead() bloquent (prévention starvation)
		 *   - mReaders peut être > 1 uniquement si mWriters == 0 et mWritersWaiting == 0
		 *
		 * Politique d'ordonnancement :
		 *   • Préférence aux writers en attente : évite la starvation des écritures
		 *   • Lectures concurrentes maximales : tous les readers actifs peuvent lire ensemble
		 *   • Notification sélective : NotifyOne() pour writers, NotifyAll() pour readers
		 *
		 * Cas d'usage typiques :
		 *   - Cache en mémoire avec lectures fréquentes et mises à jour rares
		 *   - Configuration partagée : lecture par nombreux threads, écriture par admin
		 *   - Structures de données immuables avec mise à jour par copy-on-write
		 *   - Index de recherche : lectures parallèles, rebuild périodique exclusif
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkReaderWriterLock {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET RÈGLES DE COPIE
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur par défaut : initialise les compteurs à zéro.
				 * @note Garantie noexcept : aucune allocation ni exception possible.
				 * @note Le verrou est immédiatement utilisable après construction.
				 */
				NkReaderWriterLock() noexcept;

				/**
				 * @brief Constructeur de copie supprimé : verrou non-copiable.
				 * @note Un verrou représente une ressource de synchronisation unique.
				 */
				NkReaderWriterLock(const NkReaderWriterLock &) = delete;

				/** @brief Opérateur d'affectation supprimé : verrou non-affectable. */
				NkReaderWriterLock &operator=(const NkReaderWriterLock &) = delete;

				// -------------------------------------------------------------
				// API LECTURE (shared access)
				// -------------------------------------------------------------

				/**
				 * @fn LockRead
				 * @brief Acquiert le verrou en mode lecture (partagé).
				 * @note Plusieurs threads peuvent détenir le verrou en lecture simultanément.
				 * @note Bloque si un writer est actif OU si des writers sont en attente.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @warning Ne pas appeler LockRead() depuis un thread qui détient déjà un lock
				 *          sur ce verrou (sauf si NkRecursiveMutex est utilisé en interne).
				 */
				void LockRead() noexcept;

				/**
				 * @fn TryLockRead
				 * @brief Tente d'acquérir le verrou en lecture sans blocage.
				 * @return true si acquis, false si un writer est actif ou en attente.
				 * @note Retourne immédiatement dans tous les cas (non-bloquant).
				 * @note Utile pour les algorithmes avec fallback rapide.
				 */
				[[nodiscard]] nk_bool TryLockRead() noexcept;

				/**
				 * @fn UnlockRead
				 * @brief Libère le verrou en mode lecture.
				 * @note Décrémente le compteur de readers.
				 * @note Si ce thread était le dernier reader, notifie un writer en attente.
				 * @warning Doit être appelé par le thread qui a acquis le lock en lecture.
				 * @warning Appel sans LockRead() préalable = comportement indéfini.
				 */
				void UnlockRead() noexcept;

				// -------------------------------------------------------------
				// API ÉCRITURE (exclusive access)
				// -------------------------------------------------------------

				/**
				 * @fn LockWrite
				 * @brief Acquiert le verrou en mode écriture (exclusif).
				 * @note Seul un thread peut détenir le verrou en écriture à la fois.
				 * @note Exclut tous les readers et autres writers pendant la détention.
				 * @note Bloque jusqu'à ce que tous les readers actifs aient terminé.
				 * @note Thread-safe : peut être appelé depuis n'importe quel thread.
				 * @warning Ne pas appeler LockWrite() depuis un thread qui détient déjà un lock.
				 */
				void LockWrite() noexcept;

				/**
				 * @fn TryLockWrite
				 * @brief Tente d'acquérir le verrou en écriture sans blocage.
				 * @return true si acquis, false si des readers/writers sont actifs ou en attente.
				 * @note Retourne immédiatement dans tous les cas (non-bloquant).
				 * @note Utile pour les mises à jour opportunistes avec fallback.
				 */
				[[nodiscard]] nk_bool TryLockWrite() noexcept;

				/**
				 * @fn UnlockWrite
				 * @brief Libère le verrou en mode écriture.
				 * @note Décrémente le compteur de writers.
				 * @note Notifie tous les readers en attente, puis un writer si présent.
				 * @warning Doit être appelé par le thread qui a acquis le lock en écriture.
				 * @warning Appel sans LockWrite() préalable = comportement indéfini.
				 */
				void UnlockWrite() noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (état interne du verrou)
				// -------------------------------------------------------------

				nk_uint32 mReaders;		   ///< Nombre de lecteurs actuellement détenteurs du verrou
				nk_uint32 mWriters;		   ///< Nombre d'écrivains actifs (0 ou 1 par invariant)
				nk_uint32 mWritersWaiting; ///< Nombre d'écrivains en attente (pour prévention de starvation)
				mutable NkMutex mMutex;	   ///< Mutex pour protéger l'accès concurrent aux compteurs
				mutable NkConditionVariable mReadCondVar;  ///< Condition variable pour l'attente des readers
				mutable NkConditionVariable mWriteCondVar; ///< Condition variable pour l'attente des writers
		};

		/**
		 * @class NkReadLock
		 * @brief Guard RAII pour verrouillage en lecture sur NkReaderWriterLock.
		 *
		 * Pattern Resource Acquisition Is Initialization :
		 *   - Acquisition du read lock dans le constructeur (immédiate)
		 *   - Libération automatique dans le destructeur (garantie même en cas d'exception)
		 *   - Non-copiable : un lock ne peut être dupliqué (ressource unique)
		 *
		 * Avantages :
		 *   - Prévention systématique des oublis d'UnlockRead()
		 *   - Code plus lisible : la portée du lock est visuellement délimitée
		 *   - Sécurité exceptionnelle : rollback automatique sur throw
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkReadLock {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET DESTRUCTEUR
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : acquiert immédiatement le read lock.
				 * @param lock Référence vers le NkReaderWriterLock à protéger.
				 * @note Garantie noexcept : LockRead() ne lève pas d'exception.
				 * @note Le verrou en lecture est détenu dès la fin de cette ligne.
				 */
				explicit NkReadLock(NkReaderWriterLock &lock) noexcept;

				/**
				 * @brief Destructeur : libère automatiquement le read lock.
				 * @note Garantie noexcept : UnlockRead() est toujours sûr.
				 * @note Appel automatique à la sortie de portée (même sur exception).
				 */
				~NkReadLock() noexcept;

				// -------------------------------------------------------------
				// RÈGLES DE COPIE (INTERDITES)
				// -------------------------------------------------------------

				/** @brief Constructeur de copie supprimé : lock non-copiable. */
				NkReadLock(const NkReadLock &) = delete;

				/** @brief Opérateur d'affectation supprimé : lock non-affectable. */
				NkReadLock &operator=(const NkReadLock &) = delete;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS
				// -------------------------------------------------------------

				/** @brief Référence vers le verrou géré. */
				NkReaderWriterLock &mLock;
		};

		/**
		 * @class NkWriteLock
		 * @brief Guard RAII pour verrouillage en écriture sur NkReaderWriterLock.
		 *
		 * Pattern Resource Acquisition Is Initialization :
		 *   - Acquisition du write lock dans le constructeur (immédiate)
		 *   - Libération automatique dans le destructeur (garantie même en cas d'exception)
		 *   - Non-copiable : un lock ne peut être dupliqué (ressource unique)
		 *
		 * Différence vs NkReadLock :
		 *   - NkWriteLock : accès exclusif, exclut tous les autres threads
		 *   - NkReadLock  : accès partagé, compatible avec d'autres readers
		 *   - Choisir en fonction du type d'accès requis (lecture vs modification)
		 */
		class NKENTSEU_THREADING_CLASS_EXPORT NkWriteLock {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET DESTRUCTEUR
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : acquiert immédiatement le write lock.
				 * @param lock Référence vers le NkReaderWriterLock à protéger.
				 * @note Garantie noexcept : LockWrite() ne lève pas d'exception.
				 * @note Le verrou en écriture est détenu dès la fin de cette ligne.
				 */
				explicit NkWriteLock(NkReaderWriterLock &lock) noexcept;

				/**
				 * @brief Destructeur : libère automatiquement le write lock.
				 * @note Garantie noexcept : UnlockWrite() est toujours sûr.
				 * @note Appel automatique à la sortie de portée (même sur exception).
				 */
				~NkWriteLock() noexcept;

				// -------------------------------------------------------------
				// RÈGLES DE COPIE (INTERDITES)
				// -------------------------------------------------------------

				/** @brief Constructeur de copie supprimé : lock non-copiable. */
				NkWriteLock(const NkWriteLock &) = delete;

				/** @brief Opérateur d'affectation supprimé : lock non-affectable. */
				NkWriteLock &operator=(const NkWriteLock &) = delete;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS
				// -------------------------------------------------------------

				/** @brief Référence vers le verrou géré. */
				NkReaderWriterLock &mLock;
		};

	} // namespace threading
} // namespace nkentseu

#endif

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================