// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
/**
 * @file NkQuery.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les requêtes typées : parcourir les entités qui portent (ou non) une combinaison de composants.
 * @ingroup ECSQuery
 * @note Exemple compilé : Docs/exemples/Runtime/NKECS/monde.cpp (extrait « requete »). Exemples non compilés :
 *       Docs/exemples/Runtime/NKECS/a_compiler/NkQuery.md
 */
// =============================================================================
// Query/NkQuery.h
// =============================================================================
// Système de requêtes typées pour interroger efficacement les entités de l'ECS.
//
// Une requête (`NkQueryResult<Ts...>`) permet de parcourir toutes les entités
// possédant un ensemble donné de composants. Elle s'appuie sur le graphe
// d'archétypes pour ne visiter que les groupes d'entités pertinents.
//
// Caractéristiques principales :
//   - Zéro allocation dynamique pendant l'itération.
//   - Zéro appel virtuel : tout est résolu à la compilation via des templates.
//   - Accès direct aux tableaux contigus (SoA) pour une excellente localité
//     spatiale et des optimisations SIMD.
//   - Filtres additionnels `.With<T>()` et `.Without<T>()` pour affiner la
//     sélection sans modifier la signature de base.
//   - Deux modes d'itération :
//        * `ForEach` : itère entité par entité (pratique pour la logique métier).
//        * `ForEachBatch` : itère archétype par archétype avec accès aux
//          tableaux bruts (idéal pour le traitement vectorisé/SIMD).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once

#include "NKECS/NkECSDefines.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKECS/Storage/NkArchetypeGraph.h"
#include <tuple> // pour std::tuple, std::index_sequence

namespace nkentseu {
	namespace ecs {

		// =====================================================================
		// Helpers internes pour manipuler les packs de types (namespace detail)
		// =====================================================================
		namespace detail {

			// Construit un `NkComponentMask` à partir d'une liste de types variadique.
			// Chaque bit actif correspond à l'ID d'un des types `Ts`.
			template <typename... Ts> NkComponentMask MakeMask() noexcept {
				NkComponentMask mask{};
				// Fold expression C++17 : itère sur chaque type, supprime const et référence.
				(mask.Set(NkIdOf<traits::NkRemoveConst_t<Ts>>()), ...);
				return mask;
			}

			// Retourne un pointeur vers le début du tableau brut des composants de type `T`
			// au sein de l'archétype `arch`. Utilisé pour les itérations batch.
			template <typename T> T *GetPoolPtr(NkArchetype *arch, uint32 /*row*/) noexcept {
				using TRaw = traits::NkRemoveConst_t<T>;
				return arch->ComponentData<TRaw>();
			}

		} // namespace detail

		// =====================================================================
		// NkQueryResult<Ts...>
		// =====================================================================
		/**
		 * @class NkQueryResult
		 * @brief Une requête sur le monde : les entités qui ont tous les composants Ts, plus des filtres.
		 *
		 * Construite par NkWorld::Query<Ts...>(). With<T>() et Without<T>() ajoutent des filtres ;
		 * ForEach et ForEachBatch parcourent les archétypes qui correspondent, au moment de l'appel.
		 * @tparam Ts Composants passés à la fonction de parcours ; `const T` les passe en lecture.
		 * @note Ne pas ajouter ni retirer de composant pendant un parcours : passer par
		 *       NkWorld::AddDeferred ou un tampon de commandes.
		 * @ingroup ECSQuery
		 */
		template <typename... Ts> class NkQueryResult {
			public:
				// -----------------------------------------------------------------
				// Constructeur (appelé par NkWorld)
				// -----------------------------------------------------------------
				// `required` : masque de base contenant tous les `Ts`.
				// `withFilter` : masque additionnel pour `.With<T>()`.
				// `withoutFilter` : masque pour `.Without<T>()`.
				NkQueryResult(NkArchetypeGraph &graph, NkEntityIndex &index, NkComponentMask required,
							  NkComponentMask withFilter, NkComponentMask withoutFilter) noexcept
					: mGraph(graph), mIndex(index), mRequired(required), mWithFilter(withFilter),
					  mWithoutFilter(withoutFilter) {
					// Fusionne `required` et `withFilter` dans le masque final d'inclusion.
					for (uint32 w = 0; w < NkComponentMask::kWords; ++w) {
						mFinalInclude.words[w] = mRequired.words[w] | mWithFilter.words[w];
					}
				}

				// -----------------------------------------------------------------
				// Filtres additionnels (fluent API)
				// -----------------------------------------------------------------

				/**
				 * @fn With
				 * @brief Exige aussi le composant T, sans le passer à la fonction de parcours.
				 * @tparam T Composant exigé (const ignoré).
				 * @return La requête elle-même, pour enchaîner les filtres.
				 */
				template <typename T> NkQueryResult &With() noexcept {
					mWithFilter.Set(NkIdOf<traits::NkRemoveConst_t<T>>());
					// Recalcule le masque final.
					for (uint32 w = 0; w < NkComponentMask::kWords; ++w) {
						mFinalInclude.words[w] = mRequired.words[w] | mWithFilter.words[w];
					}
					return *this;
				}

				/**
				 * @fn Without
				 * @brief Écarte les entités qui ont le composant T.
				 * @tparam T Composant exclu (const ignoré).
				 * @return La requête elle-même, pour enchaîner les filtres.
				 */
				template <typename T> NkQueryResult &Without() noexcept {
					mWithoutFilter.Set(NkIdOf<traits::NkRemoveConst_t<T>>());
					return *this;
				}

				// -----------------------------------------------------------------
				// ForEach : itération entité par entité
				// -----------------------------------------------------------------
				/**
				 * @fn ForEach
				 * @brief Appelle fn pour chaque entité qui correspond, archétype par archétype.
				 * @param fn Appelable `void(NkEntityId, T1&, T2&, ...)` ; un `const T` arrive en `const T&`.
				 *           Il est appelé sur le fil courant, ligne après ligne.
				 */
				template <typename Fn> void ForEach(Fn &&fn) noexcept {
					mGraph.ForEachMatching(mFinalInclude, mWithoutFilter, [&](NkArchetype *arch) noexcept {
						const uint32 count = arch->Count();
						if (count == 0) {
							return;
						}

						// Récupère un tuple contenant les pointeurs vers le début
						// de chaque pool de composants concernée.
						auto ptrs = std::make_tuple(detail::GetPoolPtr<Ts>(arch, 0)...);

						// Pointeur vers le tableau des identifiants d'entités.
						const NkEntityId *entities = arch->Entities().data;

						// Boucle sur chaque ligne (entité) de l'archétype.
						for (uint32 row = 0; row < count; ++row) {
							// Appelle `fn` avec l'identifiant et les composants à la ligne `row`.
							CallFn(fn, entities[row], ptrs, row, std::index_sequence_for<Ts...>{});
						}
					});
				}

				// -----------------------------------------------------------------
				// ForEachBatch : itération par archétype (accès aux tableaux bruts)
				// -----------------------------------------------------------------
				/**
				 * @fn ForEachBatch
				 * @brief Appelle fn une fois par archétype non vide, avec ses tableaux de composants.
				 * @param fn Appelable `void(uint32 count, const NkEntityId *entities, T1 *c1, T2 *c2, ...)` :
				 *           count lignes, les tableaux sont contigus (bon pour le traitement en masse).
				 */
				template <typename Fn> void ForEachBatch(Fn &&fn) noexcept {
					mGraph.ForEachMatching(mFinalInclude, mWithoutFilter, [&](NkArchetype *arch) noexcept {
						const uint32 count = arch->Count();
						if (count == 0) {
							return;
						}
						CallBatch(fn, arch, count, std::index_sequence_for<Ts...>{});
					});
				}

				// -----------------------------------------------------------------
				// Utilitaires de statistiques
				// -----------------------------------------------------------------

				/**
				 * @fn Count
				 * @brief Compte les entités qui correspondent (somme des archétypes compatibles).
				 * @return Le nombre d'entités au moment de l'appel.
				 */
				[[nodiscard]] uint32 Count() const noexcept {
					uint32 total = 0;
					// On doit utiliser `const_cast` car `ForEachMatching` n'est pas const.
					// (Pourrait être amélioré avec une version const de ForEachMatching).
					const_cast<NkArchetypeGraph &>(mGraph).ForEachMatching(mFinalInclude, mWithoutFilter,
																		   [&](NkArchetype *arch) noexcept {
																			   // Les entités de cet archétype.
																			   total += arch->Count();
																		   });
					return total;
				}

				/**
				 * @fn First
				 * @brief La première entité trouvée (ligne 0 du premier archétype non vide).
				 * @return Son identifiant, ou NkEntityId::Invalid() si aucune ne correspond.
				 */
				[[nodiscard]] NkEntityId First() const noexcept {
					NkEntityId result = NkEntityId::Invalid();
					const_cast<NkArchetypeGraph &>(mGraph).ForEachMatching(
						mFinalInclude, mWithoutFilter, [&](NkArchetype *arch) noexcept {
							if (!result.IsValid() && arch->Count() > 0) {
								result = arch->GetEntity(0);
							}
						});
					return result;
				}

				/**
				 * @fn Any
				 * @brief Vrai si au moins une entité correspond.
				 * @return Count() > 0.
				 */
				[[nodiscard]] bool Any() const noexcept {
					return Count() > 0;
				}

			private:
				// -----------------------------------------------------------------
				// Helper pour appeler `fn` avec les composants déroulés
				// -----------------------------------------------------------------
				template <typename Fn, typename Ptrs, size_t... Is>
				static void CallFn(Fn &fn, NkEntityId id, Ptrs &ptrs, uint32 row, std::index_sequence<Is...>) noexcept {
					// `ptrs` est un tuple de pointeurs (T1*, T2*, ...).
					// On accède à l'élément `row` de chaque tableau et on les passe à `fn`.
					fn(id, std::get<Is>(ptrs)[row]...);
				}

				// -----------------------------------------------------------------
				// Helper pour appeler `fn` en mode batch
				// -----------------------------------------------------------------
				template <typename Fn, size_t... Is>
				static void CallBatch(Fn &fn, NkArchetype *arch, uint32 count, std::index_sequence<Is...>) noexcept {
					using TPack = std::tuple<Ts...>;
					// Passe le nombre d'entités, le tableau d'IDs, et les pointeurs bruts
					// vers les tableaux de chaque type de composant.
					fn(count, arch->Entities().data, detail::GetPoolPtr<std::tuple_element_t<Is, TPack>>(arch, 0)...);
				}

				// -----------------------------------------------------------------
				// Membres privés
				// -----------------------------------------------------------------
				NkArchetypeGraph &mGraph;		// Référence au graphe d'archétypes du monde
				NkEntityIndex &mIndex;			// Référence à l'index d'entités (non utilisé ici)
				NkComponentMask mRequired;		// Masque des composants de base (Ts...)
				NkComponentMask mWithFilter;	// Composants ajoutés via .With<T>()
				NkComponentMask mWithoutFilter; // Composants exclus via .Without<T>()
				NkComponentMask mFinalInclude;	// Masque final d'inclusion (Required ∪ With)
		};

	} // namespace ecs
} // namespace nkentseu
