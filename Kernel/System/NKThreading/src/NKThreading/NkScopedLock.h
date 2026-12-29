// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkScopedLock.h
// =============================================================================
// Description :
//   Guard RAII générique pour la gestion automatique des verrous de mutex.
//   Compatible avec tout type implémentant Lock()/Unlock() (duck typing).
//
// Caractéristiques :
//   - Pattern Resource Acquisition Is Initialization (RAII)
//   - Template générique : fonctionne avec NkMutex, NkSpinLock, NkRecursiveMutex
//   - Garantie noexcept sur construction/destruction pour sécurité exceptionnelle
//   - Sémantique move-only : prévention des copies accidentelles de locks
//   - Zero overhead : implémentation inline, optimisée par le compilateur
//
// Algorithmes implémentés :
//   - Acquisition immédiate du lock dans le constructeur
//   - Libération automatique dans le destructeur (même en cas d'exception)
//   - Délégation directe aux méthodes Lock()/Unlock() du mutex sous-jacent
//
// Types disponibles :
//   NkScopedLock<TMutex> : guard générique pour tout mutex compatible
//   NkLockGuard          : alias court pour NkScopedLock<NkMutex> (cas courant)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkScopedLock.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le verrou de portée (RAII) : verrouille à la construction, déverrouille à la destruction.
 * @ingroup ThreadingUtilities
 * @note Exemple compilé : Docs/exemples/System/NKThreading/verrous.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/verrou_portee.cpp (les fragments de
 * a_compiler/NkScopedLock.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkScopedLock.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_SCOPEDLOCK_H__
#define __NKENTSEU_THREADING_SCOPEDLOCK_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion des types fondamentaux et de NkMutex pour l'alias NkLockGuard.
// Les autres types de mutex (NkSpinLock, etc.) sont supportés via duck typing.
#include "NKCore/NkTypes.h"
#include "NKThreading/NkMutex.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : threading
	// =====================================================================
	namespace threading {

		/**
		 * @class NkScopedLock
		 * @brief Guard RAII générique pour la gestion automatique des verrous.
		 *
		 * Concept requis sur TMutex (duck typing) :
		 *   - void Lock() noexcept : verrouille le mutex (bloquant ou non)
		 *   - void Unlock() noexcept : déverrouille le mutex
		 *
		 * Invariant de production :
		 *   - Le mutex est toujours verrouillé après construction réussie
		 *   - Le mutex est toujours déverrouillé à la destruction (si encore détenu)
		 *   - Aucune exception ne peut être levée (noexcept garanti)
		 *
		 * Avantages vs gestion manuelle :
		 *   - Prévention systématique des deadlocks par oubli d'Unlock()
		 *   - Sécurité exceptionnelle : rollback automatique sur throw
		 *   - Code plus lisible : la portée du lock est visuellement délimitée
		 *   - Compatible avec early returns et multiples points de sortie
		 *
		 * Sémantique de propriété :
		 *   - Non-copiable : un lock ne peut être dupliqué (ressource unique)
		 *   - Non-déplaçable : la portée du lock est liée à l'instance (design choice)
		 *   - Pour étendre la portée : utiliser un scope plus large, pas un move
		 */
		template <typename TMutex> class NkScopedLock {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS ET DESTRUCTEUR
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur : verrouille immédiatement le mutex fourni.
				 * @param mutex Référence vers le mutex à protéger.
				 * @note Garantie noexcept : Lock() ne lève pas d'exception.
				 * @note Le mutex est détenu dès la fin de cette ligne de construction.
				 * @tparam TMutex Type du mutex (doit implémenter Lock()/Unlock()).
				 */
				explicit NkScopedLock(TMutex &mutex) noexcept;

				/**
				 * @brief Destructeur : déverrouille le mutex si encore détenu.
				 * @note Garantie noexcept : Unlock() est toujours sûr.
				 * @note Appel automatique à la sortie de portée (même sur exception).
				 */
				~NkScopedLock() noexcept;

				// -------------------------------------------------------------
				// RÈGLES DE COPIE ET DÉPLACEMENT (INTERDITES)
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur de copie supprimé : lock non-copiable.
				 * @note Un mutex ne peut être détenu qu'une fois par thread.
				 */
				NkScopedLock(const NkScopedLock &) = delete;

				/** @brief Opérateur d'affectation supprimé : lock non-affectable. */
				NkScopedLock &operator=(const NkScopedLock &) = delete;

				// Note : Déplacement également interdit par design pour éviter
				// la confusion sur la portée réelle de la section critique.
				// Si transfert de propriété nécessaire, utiliser un scope plus large.

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS
				// -------------------------------------------------------------

				/** @brief Référence vers le mutex géré (non-null par construction). */
				TMutex &mMutex;
		};

		// =================================================================
		// ALIAS DE TYPE : NkLockGuard
		// =================================================================
		/**
		 * @typedef NkLockGuard
		 * @brief Alias court pour NkScopedLock<NkMutex>.
		 * @ingroup ThreadingUtilities
		 * @note Cas d'usage le plus fréquent : protection avec NkMutex standard.
		 * @note Équivalent fonctionnel à std::lock_guard<std::mutex> mais
		 *       avec les garanties noexcept et l'intégration NK entseu.
		 */
		using NkLockGuard = NkScopedLock<NkMutex>;

	} // namespace threading
} // namespace nkentseu

// -------------------------------------------------------------------------
// ALIAS GLOBAUX : Compatibilité avec code legacy (namespace nkentseu::)
// -------------------------------------------------------------------------
// Ces alias permettent d'utiliser NkScopedLock et NkLockGuard depuis
// le namespace parent nkentseu:: sans qualification threading::,
// pour compatibilité avec les modules existants (NkEventBus, etc.).
//
// Nouveau code recommandé : utiliser nkentseu::threading:: directement.
// Code legacy : ces alias assurent la rétrocompatibilité sans duplication.

// (10/10/2026) Ces deux alias vivaient a la portee GLOBALE (hors de nkentseu). Un programme qui
// ecrivait `using namespace nkentseu::threading;` puis `NkScopedLock<NkMutex>` echouait alors :
// « reference to 'NkScopedLock' is ambiguous » (l'alias global contre la classe de threading::),
// mesure avec le clang++ de NKCode sur le kit Canvas. Tous leurs usages du depot sont DANS
// nkentseu (NKEditorKit, NKECS, UnkenyEditor, NKMemory) : ils les y retrouvent. Ils vivent ici,
// et seulement ici (NKThreading.h ne les redeclare plus : un alias de modele ne se declare qu'une fois).
namespace nkentseu {
	/**
	 * @typedef NkLockGuard
	 * @brief Alias pour NkLockGuard (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkLockGuard directement.
	 */
	using NkLockGuard = threading::NkLockGuard;

	/**
	 * @typedef NkScopedLock
	 * @brief Alias template pour NkScopedLock (compatibilité legacy).
	 * @deprecated Utiliser nkentseu::threading::NkScopedLock<T> directement.
	 * @tparam T Type du mutex à protéger.
	 */
	template <typename T> using NkScopedLock = threading::NkScopedLock<T>;
} // namespace nkentseu

#endif

// =============================================================================
// IMPLÉMENTATIONS TEMPLATE (dans le header car templates)
// =============================================================================

namespace nkentseu {
	namespace threading {

		// ---------------------------------------------------------------------
		// Constructeur : acquisition immédiate du lock
		// ---------------------------------------------------------------------
		// Délègue directement à TMutex::Lock() qui doit être noexcept.
		// Le mutex est détenu immédiatement après retour du constructeur.
		//
		// Préconditions :
		//   - mutex référence valide (non-null, non-détruit)
		//   - mutex.implémente Lock() noexcept
		//
		// Postconditions :
		//   - mutex est verrouillé par le thread courant
		//   - tout code suivant s'exécute dans la section critique
		// ---------------------------------------------------------------------
		template <typename TMutex> inline NkScopedLock<TMutex>::NkScopedLock(TMutex &mutex) noexcept : mMutex(mutex) {
			mMutex.Lock();
		}

		// ---------------------------------------------------------------------
		// Destructeur : libération automatique du lock
		// ---------------------------------------------------------------------
		// Délègue directement à TMutex::Unlock() qui doit être noexcept.
		// Appel automatique à la sortie de portée, même en cas d'exception.
		//
		// Préconditions :
		//   - mMutex référence valide vers un mutex précédemment locké
		//   - le thread courant détient effectivement le verrou
		//
		// Postconditions :
		//   - mutex est déverrouillé et disponible pour d'autres threads
		//   - aucune fuite de ressource (garantie RAII)
		// ---------------------------------------------------------------------
		template <typename TMutex> inline NkScopedLock<TMutex>::~NkScopedLock() noexcept {
			mMutex.Unlock();
		}

	} // namespace threading
} // namespace nkentseu

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================