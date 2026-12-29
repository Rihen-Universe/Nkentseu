// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkThreadLocal.h
// =============================================================================
// Description :
//   Wrapper générique pour valeurs thread-local avec valeur initiale optionnelle.
//   Fournit un accès thread-safe à des données sans synchronisation explicite.
//
// Caractéristiques :
//   - Stockage thread_local natif : zero overhead de synchronisation
//   - Valeur initiale optionnelle : configurable par instance
//   - Sémantique de pointeur : opérateurs -> et * pour accès intuitif
//   - Support move semantics pour types non-copiables
//   - Garantie noexcept sur toutes les opérations publiques
//
// Algorithmes implémentés :
//   - Get() : retourne la référence thread-local avec initialisation lazy
//   - Set() : assignation avec support copy/move pour flexibilité
//   - Opérateurs : délégation vers Get() pour syntaxe pointer-like
//
// Types disponibles :
//   NkThreadLocal<T> : wrapper thread-local générique pour type T
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkThreadLocal.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Une valeur propre à chaque fil, avec une valeur initiale facultative.
 * @ingroup ThreadingUtilities
 * @note Exemple compilé : Docs/exemples/System/NKThreading/futurs.cpp
 * @note Exemple compilé : Docs/exemples/System/NKThreading/local_au_fil.cpp (les fragments de
 * a_compiler/NkThreadLocal.md)
 * @note Exemples non compilés : Docs/exemples/System/NKThreading/a_compiler/NkThreadLocal.md (trace des fragments)
 */

#pragma once

#ifndef __NKENTSEU_THREADING_THREADLOCAL_H__
#define __NKENTSEU_THREADING_THREADLOCAL_H__

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkAtomic.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
namespace nkentseu {

	// =====================================================================
	// SOUS-NAMESPACE : threading
	// =====================================================================
	namespace threading {

		// Identifiant unique par instance de NkThreadLocal (jamais réutilisé, même si une instance détruite libère son
		// adresse) : la valeur d'un fil est rangée sous cet identifiant et non sous le type T.
		namespace detail {
			inline nk_uint64 NkThreadLocalNextId() noexcept {
				static NkAtomic<nk_uint64> compteur(0);
				return compteur.FetchAdd(1) + 1;
			}
		} // namespace detail

		/**
		 * @class NkThreadLocal
		 * @brief Wrapper pour valeur stockée en mémoire thread-local.
		 *
		 * Représentation interne :
		 *   - thread_local T : stockage natif par thread (C++11)
		 *   - mInitialValue + mHasInitialValue : configuration d'initialisation
		 *   - Initialisation lazy : la valeur n'est créée qu'au premier Get()
		 *
		 * Invariant de production :
		 *   - Chaque thread voit sa propre copie indépendante de la valeur
		 *   - Aucune synchronisation requise : accès lock-free par design
		 *   - La valeur initiale est copiée/déplacée une fois par thread au premier accès
		 *
		 * Avantages vs autres approches :
		 *   - vs pthread_key_t : syntaxe C++ moderne, RAII, type-safe
		 *   - vs std::map<thread_id, T> : zero lookup overhead, cache-friendly
		 *   - vs mutex-protected global : lock-free, pas de contention
		 *
		 * Cas d'usage typiques :
		 *   - Buffers temporaires réutilisables par thread (évite realloc)
		 *   - Compteurs de statistiques par thread (agrégation finale)
		 *   - Contexte d'exécution thread-specific (logging, tracing)
		 *   - Cache de résultats intermédiaires (mémoization thread-local)
		 *
		 * Limitations :
		 *   - La valeur n'est accessible que depuis le thread qui l'a créée
		 *   - Pas de mécanisme de cleanup automatique à la fin du thread
		 *     (géré par le runtime C++ via destructeur thread_local)
		 *   - L'ordre de destruction des thread_locals est non-spécifié
		 */
		template <typename T> class NkThreadLocal {
			public:
				// -------------------------------------------------------------
				// CONSTRUCTEURS
				// -------------------------------------------------------------

				/**
				 * @brief Constructeur par défaut : pas de valeur initiale.
				 * @note La valeur sera default-constructée au premier Get() dans chaque thread.
				 * @note T doit être default-constructible si aucune valeur initiale n'est fournie.
				 */
				NkThreadLocal() = default;

				/** @brief Copie : reprend la valeur initiale, mais reçoit sa propre identité (valeurs par fil
				 * indépendantes). */
				NkThreadLocal(const NkThreadLocal &other)
					: mInitialValue(other.mInitialValue), mHasInitialValue(other.mHasInitialValue) {
				}

				/** @brief Affectation : reprend la valeur initiale ; l'identité de l'instance ne change pas. */
				NkThreadLocal &operator=(const NkThreadLocal &other) {
					mInitialValue = other.mInitialValue;
					mHasInitialValue = other.mHasInitialValue;
					return *this;
				}

				/**
				 * @brief Constructeur avec valeur initiale (copie).
				 * @param initialValue Valeur à utiliser pour l'initialisation thread-local.
				 * @note La valeur est copiée dans mInitialValue pour réutilisation par thread.
				 * @note Chaque thread recevra sa propre copie de initialValue au premier accès.
				 * @tparam T doit être copy-constructible.
				 */
				explicit NkThreadLocal(const T &initialValue);

				/**
				 * @brief Constructeur avec valeur initiale (déplacement).
				 * @param initialValue Valeur à déplacer pour l'initialisation thread-local.
				 * @note Plus efficace que la copie pour les types coûteux ou move-only.
				 * @note Le paramètre est déplacé dans mInitialValue via traits::NkMove.
				 * @tparam T doit être move-constructible.
				 */
				explicit NkThreadLocal(T &&initialValue);

				// -------------------------------------------------------------
				// ACCÈS À LA VALEUR THREAD-LOCAL
				// -------------------------------------------------------------

				/**
				 * @fn Get
				 * @brief Récupère la référence vers la valeur thread-local.
				 * @return Référence vers T spécifique au thread appelant.
				 * @note Initialisation lazy : la valeur est créée au premier appel dans chaque thread.
				 * @note Si une valeur initiale a été fournie, elle est utilisée ; sinon default-construct.
				 * @note Thread-safe par design : thread_local garantit l'isolation.
				 * @note Retourne toujours la même référence pour un thread donné après initialisation.
				 */
				[[nodiscard]] T &Get() const noexcept;

				/**
				 * @fn Set
				 * @brief Définit la valeur thread-local (copie).
				 * @param value Nouvelle valeur à assigner (copiée dans le storage thread-local).
				 * @note Équivalent à Get() = value mais avec sémantique explicite.
				 * @note La modification n'affecte que le thread appelant.
				 */
				void Set(const T &value) noexcept;

				/**
				 * @fn Set
				 * @brief Définit la valeur thread-local (déplacement).
				 * @param value Nouvelle valeur à assigner (déplacée dans le storage thread-local).
				 * @note Plus efficace que Set(const T&) pour les types coûteux.
				 * @note La modification n'affecte que le thread appelant.
				 */
				void Set(T &&value) noexcept;

				// -------------------------------------------------------------
				// OPÉRATEURS DE TYPE POINTERR (syntaxe intuitive)
				// -------------------------------------------------------------

				/**
				 * @fn operator->
				 * @brief Opérateur de déréférencement par flèche (mutable).
				 * @return Pointeur vers la valeur thread-local pour accès membre.
				 * @note Permet la syntaxe : threadLocal->memberFunction().
				 * @note Délègue vers Get() puis prend l'adresse.
				 */
				T *operator->() noexcept;

				/**
				 * @fn operator->
				 * @brief Opérateur de déréférencement par flèche (const).
				 * @return Pointeur const vers la valeur thread-local.
				 * @note Permet la syntaxe const-correcte : constThreadLocal->memberFunction().
				 */
				const T *operator->() const noexcept;

				/**
				 * @fn operator*
				 * @brief Opérateur de déréférencement par astérisque (mutable).
				 * @return Référence vers la valeur thread-local.
				 * @note Permet la syntaxe : (*threadLocal).member ou *threadLocal = newValue.
				 */
				T &operator*() noexcept;

				/**
				 * @fn operator*
				 * @brief Opérateur de déréférencement par astérisque (const).
				 * @return Référence const vers la valeur thread-local.
				 * @note Permet l'accès en lecture seule via *constThreadLocal.
				 */
				const T &operator*() const noexcept;

			private:
				// -------------------------------------------------------------
				// MEMBRES PRIVÉS (configuration d'initialisation)
				// -------------------------------------------------------------

				/**
				 * @brief Valeur initiale à utiliser pour le premier Get() dans chaque thread.
				 * @note Stockée pour être copiée/déplacée lors de l'initialisation lazy.
				 */
				T mInitialValue;

				/**
				 * @brief Flag indiquant si une valeur initiale a été fournie.
				 * @note Si false : la valeur sera default-constructée au premier accès.
				 * @note Si true : mInitialValue sera utilisé pour l'initialisation.
				 */
				nk_bool mHasInitialValue;

				/** @brief Identité unique de l'instance (clé des valeurs par fil). */
				nk_uint64 mId = detail::NkThreadLocalNextId();

				/** @brief Maillon d'une valeur d'un fil pour une instance. */
				struct Maillon {
						nk_uint64 id;
						T value;
						Maillon *next;
				};

				/** @brief Valeurs d'un fil, pour toutes les instances de ce T ; libérées à la fin du fil. */
				struct Registre {
						Maillon *head = nullptr;

						~Registre() {
							while (head) {
								Maillon *next = head->next;
								delete head;
								head = next;
							}
						}
				};
		};

	} // namespace threading
} // namespace nkentseu

// -------------------------------------------------------------------------
// SECTION 3 : NAMESPACE LEGACY (compatibilité rétroactive)
// -------------------------------------------------------------------------
// Ces alias dans nkentseu sont conservés uniquement pour la
// rétrocompatibilité avec le code existant. Tout nouveau code doit
// utiliser directement le namespace nkentseu::threading.
// =====================================================================
namespace nkentseu {

	// -----------------------------------------------------------------
	// ALIAS LEGACY : NkThreadLocal<T>
	// -----------------------------------------------------------------
	/**
	 * @typedef NkThreadLocal
	 * @brief Alias de compatibilité legacy pour NkThreadLocal<T>.
	 * @ingroup LegacyCompatibility
	 * @deprecated Utiliser nkentseu::threading::NkThreadLocal<T> directement.
	 * @tparam T Type de la valeur stockée en thread-local.
	 * @note Résolu à la compilation : zero runtime overhead.
	 * @note La spécialisation template est également redirigée correctement.
	 */
	template <typename T> using NkThreadLocal = ::nkentseu::threading::NkThreadLocal<T>;

} // namespace nkentseu

#endif

// =============================================================================
// IMPLÉMENTATIONS TEMPLATE (dans le header car templates)
// =============================================================================

namespace nkentseu {
	namespace threading {

		// ---------------------------------------------------------------------
		// Constructeur : initialisation par copie
		// ---------------------------------------------------------------------
		// Copie la valeur fournie dans mInitialValue et marque le flag.
		// Chaque thread recevra sa propre copie lors du premier Get().
		// ---------------------------------------------------------------------
		template <typename T>
		inline NkThreadLocal<T>::NkThreadLocal(const T &initialValue)
			: mInitialValue(initialValue), mHasInitialValue(true) {
			// Copie de la valeur initiale pour réutilisation thread-local
			// mHasInitialValue = true indique d'utiliser mInitialValue
		}

		// ---------------------------------------------------------------------
		// Constructeur : initialisation par déplacement
		// ---------------------------------------------------------------------
		// Déplace la valeur fournie dans mInitialValue via traits::NkMove.
		// Plus efficace pour les types coûteux ou move-only.
		// ---------------------------------------------------------------------
		template <typename T>
		inline NkThreadLocal<T>::NkThreadLocal(T &&initialValue)
			: mInitialValue(traits::NkMove(initialValue)), mHasInitialValue(true) {
			// Déplacement de la valeur initiale pour éviter une copie inutile
			// Particulièrement utile pour std::string, std::vector, etc.
		}

		// ---------------------------------------------------------------------
		// Méthode : Get (accès à la valeur thread-local)
		// ---------------------------------------------------------------------
		// Retourne une référence vers la valeur stockée en thread_local.
		//
		// Comportement d'initialisation lazy :
		//   - Au premier appel dans un thread : la variable thread_local est
		//     initialisée avec mInitialValue (si fourni) ou default-constructée
		//   - Aux appels suivants : retourne directement la référence existante
		//
		// Garantie thread-safety :
		//   - thread_local est géré par le runtime C++ : isolation garantie
		//   - Aucune synchronisation explicite requise : lock-free par design
		//   - L'initialisation de thread_local est thread-safe en C++11+
		//
		// Note sur la sémantique const :
		//   - La méthode est marquée const car elle ne modifie pas l'état
		//     observable de l'instance NkThreadLocal (mInitialValue, etc.)
		//   - Mais elle retourne une référence mutable vers la valeur thread-local
		//   - C'est intentionnel : permet Get().member = newValue même sur const NkThreadLocal
		// ---------------------------------------------------------------------
		template <typename T> inline T &NkThreadLocal<T>::Get() const noexcept {
			// Une valeur par instance ET par fil : le registre du fil (un par type T) range un maillon par instance.
			// Avant le 25/12/2026, « thread_local T value » ici donnait UNE valeur par type, partagée par toutes les
			// instances de NkThreadLocal<T>. Une instance détruite laisse son maillon jusqu'à la fin du fil.
			thread_local Registre registre;
			for (Maillon *m = registre.head; m != nullptr; m = m->next) {
				if (m->id == mId) {
					return m->value;
				}
			}
			Maillon *neuf = mHasInitialValue ? new Maillon{mId, mInitialValue, registre.head}
											 : new Maillon{mId, T{}, registre.head};
			registre.head = neuf;
			return neuf->value;
		}

		// ---------------------------------------------------------------------
		// Méthode : Set (assignation par copie)
		// ---------------------------------------------------------------------
		// Assigne une nouvelle valeur à la variable thread-local via copie.
		// Équivalent sémantique à Get() = value mais avec nom explicite.
		// ---------------------------------------------------------------------
		template <typename T> inline void NkThreadLocal<T>::Set(const T &value) noexcept {
			Get() = value;
		}

		// ---------------------------------------------------------------------
		// Méthode : Set (assignation par déplacement)
		// ---------------------------------------------------------------------
		// Assigne une nouvelle valeur à la variable thread-local via déplacement.
		// Plus efficace que Set(const T&) pour les types coûteux.
		// ---------------------------------------------------------------------
		template <typename T> inline void NkThreadLocal<T>::Set(T &&value) noexcept {
			Get() = traits::NkMove(value);
		}

		// ---------------------------------------------------------------------
		// Opérateur : operator-> (mutable)
		// ---------------------------------------------------------------------
		// Permet l'accès aux membres de T via syntaxe pointer-like.
		// Exemple : threadLocal->size() au lieu de threadLocal.Get().size()
		// ---------------------------------------------------------------------
		template <typename T> inline T *NkThreadLocal<T>::operator->() noexcept {
			return &Get();
		}

		// ---------------------------------------------------------------------
		// Opérateur : operator-> (const)
		// ---------------------------------------------------------------------
		// Version const-correct de operator-> pour accès en lecture seule.
		// ---------------------------------------------------------------------
		template <typename T> inline const T *NkThreadLocal<T>::operator->() const noexcept {
			return &Get();
		}

		// ---------------------------------------------------------------------
		// Opérateur : operator* (mutable)
		// ---------------------------------------------------------------------
		// Permet la déréférenciation explicite via syntaxe *threadLocal.
		// Utile pour les opérations qui nécessitent une référence explicite.
		// ---------------------------------------------------------------------
		template <typename T> inline T &NkThreadLocal<T>::operator*() noexcept {
			return Get();
		}

		// ---------------------------------------------------------------------
		// Opérateur : operator* (const)
		// ---------------------------------------------------------------------
		// Version const-correct de operator* pour accès en lecture seule.
		// ---------------------------------------------------------------------
		template <typename T> inline const T &NkThreadLocal<T>::operator*() const noexcept {
			return Get();
		}

	} // namespace threading
} // namespace nkentseu

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================