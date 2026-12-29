// =============================================================================
// FICHIER  : Modules/System/NKReflection/src/NKReflection/NkContainerTrait.h
// MODULE   : NKReflection
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// DATE     : 2026-06-24
// VERSION  : 1.0.0
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
// Description :
//   Reflexion des conteneurs sequentiels (Phase 3). Fournit un descripteur
//   type-erased NkContainerDescriptor permettant d'iterer/muter un conteneur
//   (NkVector<T>) via une instance void* sans connaitre T a la compilation :
//   GetCount, GetElementPtr, PushBackDefault, Clear + NkType de l'element.
//
//   Mecanique : NkContainerOf<NkVector<T>>() genere (static local) un descripteur
//   dont les callbacks sont des thunks templates instancies pour T. Aucune
//   allocation : function pointers + NkType*.
//
//   Zero-STL : conteneurs maison, aucune dependance std::.
// =============================================================================

#pragma once

#ifndef NK_REFLECTION_NKCONTAINERTRAIT_H
#define NK_REFLECTION_NKCONTAINERTRAIT_H

/**
 * @file NkContainerTrait.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Réflexion des conteneurs séquentiels : NkContainerDescriptor parcourt et modifie un NkVector<T> reçu en
 *        void* (compter, lire un élément, ajouter, vider) sans connaître T à la compilation.
 * @ingroup ReflectionModule
 */

#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKReflection/NkType.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	namespace reflection {

		// =================================================================
		// STRUCTURE : NkContainerDescriptor (type-erased)
		// =================================================================
		/**
		 * @struct NkContainerDescriptor
		 * @brief Vue type-erased d'un conteneur sequentiel reflechi.
		 *
		 * Toutes les operations prennent un void* vers l'instance du conteneur
		 * (ex. NkVector<nk_int32>*). Le NkType de l'element permet de router la
		 * (de)serialisation de chaque element via les memes regles que les
		 * proprietes scalaires/objets.
		 * @ingroup ReflectionModule
		 */
		struct NkContainerDescriptor {
				/**
				 * @brief Rend le nombre d'elements du conteneur pointe.
				 */
				using GetCountFn = nk_usize (*)(const void *container);

				/**
				 * @brief Rend l'adresse modifiable de l'element d'indice `index` (le conteneur garde la memoire).
				 */
				using GetElementFn = void *(*)(void *container, nk_usize index);

				/**
				 * @brief Rend l'adresse en lecture seule de l'element d'indice `index`.
				 */
				using GetElementCFn = const void *(*)(const void *container, nk_usize index);

				/**
				 * @brief Ajoute un element par defaut a la fin et rend son adresse.
				 */
				using PushBackFn = void *(*)(void *container); // retourne ptr du nouvel element

				/**
				 * @brief Vide le conteneur.
				 */
				using ClearFn = void (*)(void *container);

				/**
				 * @brief Redimensionne le conteneur a `count` elements.
				 */
				using ResizeFn = void (*)(void *container, nk_usize count);

				const NkType *elementType = nullptr; ///< NkType de l'element
				GetCountFn getCount = nullptr;
				GetElementFn getElement = nullptr;
				GetElementCFn getElementC = nullptr;
				PushBackFn pushBack = nullptr; ///< push_back(T{}) -> &element
				ClearFn clear = nullptr;
				ResizeFn resize = nullptr;

				/**
				 * @brief Rend true si le type d'element et la lecture du nombre d'elements sont renseignes.
				 * @return true si elementType et getCount ne sont pas nuls.
				 */
				nk_bool IsValid() const {
					return elementType != nullptr && getCount != nullptr;
				}

				/**
				 * @brief Nombre d'elements de `container` ; 0 si l'operation n'est pas renseignee.
				 * @param container Adresse du conteneur (par exemple un NkVector<T>*).
				 * @return Le nombre d'elements, ou 0.
				 */
				nk_usize GetCount(const void *container) const {
					return getCount ? getCount(container) : 0;
				}

				/**
				 * @brief Adresse modifiable de l'element `index` de `container` ; nullptr si l'operation manque. Aucun
				 * controle de borne.
				 * @param container Adresse du conteneur.
				 * @param index     Rang de l'element, de 0 a GetCount() - 1 (non verifie).
				 * @return L'adresse de l'element (le conteneur garde la memoire), ou nullptr.
				 */
				void *GetElementPtr(void *container, nk_usize index) const {
					return getElement ? getElement(container, index) : nullptr;
				}

				/**
				 * @brief Adresse en lecture seule de l'element `index` de `container` ; nullptr si l'operation manque.
				 * Aucun controle de borne.
				 * @param container Adresse du conteneur, en lecture.
				 * @param index     Rang de l'element, de 0 a GetCount() - 1 (non verifie).
				 * @return L'adresse constante de l'element, ou nullptr.
				 */
				const void *GetElementPtr(const void *container, nk_usize index) const {
					return getElementC ? getElementC(container, index) : nullptr;
				}

				/**
				 * @brief Ajoute un element par defaut a la fin de `container` et rend son adresse ; nullptr si
				 * l'operation manque.
				 * @param container Adresse du conteneur.
				 * @return L'adresse du nouvel element (construit par defaut), ou nullptr.
				 */
				void *PushBackDefault(void *container) const {
					return pushBack ? pushBack(container) : nullptr;
				}

				/**
				 * @brief Vide `container` ; sans effet si l'operation n'est pas renseignee.
				 * @param container Adresse du conteneur a vider.
				 */
				void Clear(void *container) const {
					if (clear) {
						clear(container);
					}
				}
		};

		// =================================================================
		// THUNKS TEMPLATES : NkVector<T>
		// =================================================================
		namespace detail {

			template <typename T> nk_usize NkVecGetCount(const void *c) {
				return static_cast<const NkVector<T> *>(c)->Size();
			}

			template <typename T> void *NkVecGetElement(void *c, nk_usize i) {
				NkVector<T> *v = static_cast<NkVector<T> *>(c);
				return &(*v)[i];
			}

			template <typename T> const void *NkVecGetElementC(const void *c, nk_usize i) {
				const NkVector<T> *v = static_cast<const NkVector<T> *>(c);
				return &(*v)[i];
			}

			template <typename T> void *NkVecPushBack(void *c) {
				NkVector<T> *v = static_cast<NkVector<T> *>(c);
				v->PushBack(T());
				return &(*v)[v->Size() - 1];
			}

			template <typename T> void NkVecClear(void *c) {
				static_cast<NkVector<T> *>(c)->Clear();
			}

			template <typename T> void NkVecResize(void *c, nk_usize n) {
				static_cast<NkVector<T> *>(c)->Resize(n);
			}

		} // namespace detail

		// =================================================================
		// FABRIQUE : NkContainerOf<Container>()
		// =================================================================
		/**
		 * @brief Trait primaire : par defaut, un type n'est PAS un conteneur.
		 *        IsContainer = false et descriptor invalide.
		 */
		template <typename C> struct NkContainerTrait {
				/** @brief Faux : le type C n'est pas un conteneur reflechi. */
				static constexpr nk_bool IsContainer = false;

				/**
				 * @brief Rend nullptr : un type qui n'est pas un conteneur n'a pas de descripteur.
				 * @return nullptr.
				 */
				static const NkContainerDescriptor *Descriptor() {
					return nullptr;
				}
		};

		/**
		 * @brief Specialisation pour NkVector<T> : conteneur sequentiel.
		 */
		template <typename T> struct NkContainerTrait<NkVector<T>> {
				/** @brief Vrai : NkVector<T> est un conteneur sequentiel reflechi. */
				static constexpr nk_bool IsContainer = true;

				/**
				 * @brief Descripteur partage (cree une seule fois) des operations de NkVector<T>.
				 * @return Adresse du descripteur statique ; il appartient au trait, ne pas liberer.
				 */
				static const NkContainerDescriptor *Descriptor() {
					static NkContainerDescriptor desc = MakeDescriptor();
					return &desc;
				}

			private:
				static NkContainerDescriptor MakeDescriptor() {
					NkContainerDescriptor d;
					d.elementType = &NkTypeOf<T>();
					d.getCount = &detail::NkVecGetCount<T>;
					d.getElement = &detail::NkVecGetElement<T>;
					d.getElementC = &detail::NkVecGetElementC<T>;
					d.pushBack = &detail::NkVecPushBack<T>;
					d.clear = &detail::NkVecClear<T>;
					d.resize = &detail::NkVecResize<T>;
					return d;
				}
		};

		/**
		 * @brief Helper de confort : descripteur pour un type conteneur C.
		 * @return Pointeur vers le descripteur statique, nullptr si non-conteneur.
		 */
		template <typename C> const NkContainerDescriptor *NkContainerOf() {
			return NkContainerTrait<C>::Descriptor();
		}

	} // namespace reflection

} // namespace nkentseu

#endif // NK_REFLECTION_NKCONTAINERTRAIT_H

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================
