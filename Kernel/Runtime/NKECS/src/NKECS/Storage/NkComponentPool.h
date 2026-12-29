// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkComponentPool.h
// =============================================================================
// Description :
//   Le pool des composants d'un type au sein d'un archétype.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
// Pool de composants pour un type spécifique au sein d'un archétype.
//
// Cette classe gère un tableau contigu d'instances d'un même type de composant.
// Elle est conçue pour être utilisée en interne par `NkArchetype` et n'est
// normalement pas manipulée directement par l'utilisateur final.
//
// Caractéristiques :
//   - Layout mémoire SoA (Structure of Arrays) : toutes les instances du même
//     type sont stockées de manière contiguë pour une excellente localité
//     spatiale et la possibilité d'optimisations SIMD.
//   - Gestion automatique du cycle de vie : construction, destruction,
//     déplacement, copie via les pointeurs de fonction fournis par
//     `ComponentMeta`.
//   - Pas d'allocation individuelle par élément : un seul bloc mémoire aligné.
//   - Aucune fonction virtuelle (ABI stable et performances maximales).
//   - Croissance dynamique avec stratégie 1.5x.
// =============================================================================

#pragma once

#include "NKECS/NkECSDefines.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKMemory/NkAllocator.h" // pour nkentseu::memory::NkAlloc / NkFree
#include "NKMemory/NkUtils.h"	  // NkMemCopy / NkMemZero (composants triviaux, 25/11/2026)

namespace nkentseu {
	namespace ecs {

		// =====================================================================
		// NkComponentPool
		// =====================================================================
		/**
		 * @class NkComponentPool
		 * @brief Le tableau contigu des valeurs d'UN type de composant dans un archétype.
		 *
		 * Le type n'est connu que par ses métadonnées (ComponentMeta : taille, alignement, crochets de
		 * construction, copie, déplacement, destruction). Un composant de taille nulle (une étiquette)
		 * n'occupe aucune mémoire : seule la taille logique compte.
		 * @note La réserve possède son bloc (NkAlloc / NkFree). Elle est créée par NkArchetype ; non copiable.
		 *       Exemples non compilés : Docs/exemples/Runtime/NKECS/a_compiler/NkComponentPool.md
		 * @ingroup ECSStorage
		 */
		class NkComponentPool {
			public:
				// -----------------------------------------------------------------
				// Constructeurs / Destructeur / Sémantique de copie et déplacement
				// -----------------------------------------------------------------

				// Constructeur par défaut (pool vide sans métadonnées).
				NkComponentPool() noexcept = default;

				// Construit une pool associée aux métadonnées `meta`.
				// Les métadonnées définissent la taille, l'alignement et les
				// fonctions de cycle de vie du composant.
				explicit NkComponentPool(const ComponentMeta *meta) noexcept : mMeta(meta) {
					NKECS_ASSERT(meta != nullptr);
				}

				// Destructeur : détruit tous les éléments et libère le bloc mémoire.
				~NkComponentPool() noexcept {
					Clear();
					if (mData != nullptr) {
						nkentseu::memory::NkFree(mData);
						mData = nullptr;
					}
					mCapacity = 0;
				}

				// Copie interdite (chaque pool est unique au sein de son archétype).
				NkComponentPool(const NkComponentPool &) = delete;
				NkComponentPool &operator=(const NkComponentPool &) = delete;

				// Déplacement autorisé (pour stockage dans des conteneurs).
				NkComponentPool(NkComponentPool &&o) noexcept
					: mMeta(o.mMeta), mData(o.mData), mSize(o.mSize), mCapacity(o.mCapacity) {
					// L'objet source devient vide (il ne possède plus les données).
					o.mData = nullptr;
					o.mSize = 0;
					o.mCapacity = 0;
				}

				/**
				 * @fn operator=
				 * @brief Détruit le contenu actuel, puis prend le bloc de `o`.
				 * @param o Réserve source, laissée vide.
				 * @return Cette réserve.
				 */
				NkComponentPool &operator=(NkComponentPool &&o) noexcept {
					if (this != &o) {
						// Destruction explicite de l'état actuel.
						this->~NkComponentPool();
						// Reconstruction par déplacement.
						new (this) NkComponentPool(traits::NkMove(o));
					}
					return *this;
				}

				// -----------------------------------------------------------------
				// Accesseurs (lecture seule)
				// -----------------------------------------------------------------
				/**
				 * @fn Size
				 * @brief Le nombre de valeurs stockées.
				 * @return La taille logique.
				 */
				[[nodiscard]] uint32 Size() const noexcept {
					return mSize;
				}

				/**
				 * @fn Capacity
				 * @brief Le nombre de valeurs que le bloc actuel peut tenir sans réallouer.
				 * @return La capacité (0 pour une étiquette).
				 */
				[[nodiscard]] uint32 Capacity() const noexcept {
					return mCapacity;
				}

				/**
				 * @fn Empty
				 * @brief Vrai si la réserve ne contient aucune valeur.
				 * @return Size() == 0.
				 */
				[[nodiscard]] bool Empty() const noexcept {
					return mSize == 0;
				}

				/**
				 * @fn Meta
				 * @brief Les métadonnées du type stocké.
				 * @return Le pointeur donné à la construction (nullptr pour une réserve par défaut).
				 */
				[[nodiscard]] const ComponentMeta *Meta() const noexcept {
					return mMeta;
				}

				/**
				 * @fn At
				 * @brief L'adresse de la valeur `index`.
				 * @param index Ligne, inférieure à Size() (assertion).
				 * @return Son adresse ; nullptr pour une étiquette ou une réserve sans métadonnées.
				 */
				[[nodiscard]] void *At(uint32 index) const noexcept {
					if (!mMeta)
						return nullptr;
					NKECS_ASSERT(index < mSize);
					if (mMeta->isZeroSize) {
						return nullptr;
					}
					// Calcul de l'adresse : base + index * taille_de_l'élément.
					return static_cast<uint8 *>(mData) + static_cast<usize>(index) * mMeta->size;
				}

				/**
				 * @fn AtTyped
				 * @brief At(index) converti en T*.
				 * @tparam T Type stocké ; non vérifié, il doit être celui des métadonnées.
				 * @param index Ligne, inférieure à Size() (assertion).
				 * @return Pointeur sur la valeur, ou nullptr comme At.
				 */
				template <typename T> [[nodiscard]] T *AtTyped(uint32 index) const noexcept {
					return static_cast<T *>(At(index));
				}

				// Adresse brute du slot `index` SANS borne sur mSize (contrairement à
				// At qui asserte index < mSize). Réservé aux chemins d'écriture qui
				// construisent à la position mSize (PushDefault/PushCopy/PushMove)
				// AVANT d'incrémenter la taille logique. La capacité doit être
				// garantie au préalable (Reserve).
				/**
				 * @fn Slot
				 * @brief L'adresse de la case `index`, SANS contrôle par rapport à Size().
				 * @param index Case, inférieure à Capacity() (à garantir par Reserve).
				 * @return Son adresse ; nullptr pour une étiquette ou une réserve sans métadonnées.
				 */
				[[nodiscard]] void *Slot(uint32 index) const noexcept {
					if (!mMeta || mMeta->isZeroSize) {
						return nullptr;
					}
					return static_cast<uint8 *>(mData) + static_cast<usize>(index) * mMeta->size;
				}

				/**
				 * @fn Data
				 * @brief Le tableau brut des valeurs, pour un parcours en masse.
				 * @tparam T Type stocké ; non vérifié.
				 * @return Pointeur sur la première valeur (nullptr si rien n'est alloué).
				 */
				template <typename T> [[nodiscard]] T *Data() const noexcept {
					return static_cast<T *>(mData);
				}

				// -----------------------------------------------------------------
				// Mutations (ajout, suppression, migration)
				// -----------------------------------------------------------------

				/**
				 * @fn PushDefault
				 * @brief Ajoute à la fin une valeur construite par défaut (ou mise à zéro sans crochet).
				 * @return La ligne de la nouvelle valeur (l'ancienne taille) ; sans métadonnées, Size() sans ajout.
				 */
				uint32 PushDefault() noexcept {
					if (!mMeta)
						return mSize;
					// Garantit la capacité avant d'écrire.
					Reserve(mSize + 1);
					if (!mMeta->isZeroSize && mMeta->defaultConstruct != nullptr) {
						mMeta->defaultConstruct(Slot(mSize), 1);
					} else if (!mMeta->isZeroSize) {
						// (25/11/2026, scripts) Sans crochet : composant TRIVIAL (déclaré par un script,
						// NkTypeRegistry::RegisterDynamic) ; ses octets partent de zéro. Même convention que
						// Reserve, qui copie déjà les octets quand moveConstruct est absent.
						::nkentseu::memory::NkMemZero(Slot(mSize), mMeta->size);
					}
					// Incrémente la taille logique.
					return mSize++;
				}

				/**
				 * @fn PushCopy
				 * @brief Ajoute à la fin une copie de la valeur pointée par `src`.
				 * @param src Valeur du même type ; si elle est nulle, la valeur est construite par défaut (ou à zéro).
				 * @return La ligne de la nouvelle valeur ; sans métadonnées, Size() sans ajout.
				 */
				uint32 PushCopy(const void *src) noexcept {
					if (!mMeta)
						return mSize;
					// (26/12/2026) Si `src` est DANS la réserve, Reserve peut la déplacer puis libérer l'ancien tampon
					// : on retient la position de `src` et on la retrouve dans le nouveau tampon.
					const usize offset = OffsetInside(src);
					Reserve(mSize + 1);
					if (offset != kNotInside) {
						src = static_cast<const uint8 *>(mData) + offset;
					}
					if (!mMeta->isZeroSize && src != nullptr && mMeta->copyConstruct != nullptr) {
						mMeta->copyConstruct(Slot(mSize), src, 1);
					} else if (!mMeta->isZeroSize && mMeta->defaultConstruct != nullptr) {
						// Fallback si src est null ou copyConstruct absent.
						mMeta->defaultConstruct(Slot(mSize), 1);
					} else if (!mMeta->isZeroSize) {
						// (25/11/2026, scripts) Composant trivial sans crochet : copie des octets, ou zéro.
						if (src != nullptr) {
							::nkentseu::memory::NkMemCopy(Slot(mSize), src, mMeta->size);
						} else {
							::nkentseu::memory::NkMemZero(Slot(mSize), mMeta->size);
						}
					}
					return mSize++;
				}

				/**
				 * @fn PushMove
				 * @brief Ajoute à la fin une valeur déplacée depuis `src` (copie d'octets sans crochet).
				 * @param src Valeur du même type, laissée dans l'état « déplacé » ; nulle : valeur par défaut.
				 * @return La ligne de la nouvelle valeur ; sans métadonnées, Size() sans ajout.
				 */
				uint32 PushMove(void *src) noexcept {
					if (!mMeta)
						return mSize;
					// (26/12/2026) Même garde que PushCopy : `src` peut être une valeur de la réserve elle-même.
					const usize offset = OffsetInside(src);
					Reserve(mSize + 1);
					if (offset != kNotInside) {
						src = static_cast<uint8 *>(mData) + offset;
					}
					if (!mMeta->isZeroSize && src != nullptr && mMeta->moveConstruct != nullptr) {
						mMeta->moveConstruct(Slot(mSize), src, 1);
					} else if (!mMeta->isZeroSize && mMeta->defaultConstruct != nullptr) {
						mMeta->defaultConstruct(Slot(mSize), 1);
					} else if (!mMeta->isZeroSize) {
						// (25/11/2026, scripts) Composant trivial sans crochet : copie des octets, ou zéro.
						if (src != nullptr) {
							::nkentseu::memory::NkMemCopy(Slot(mSize), src, mMeta->size);
						} else {
							::nkentseu::memory::NkMemZero(Slot(mSize), mMeta->size);
						}
					}
					return mSize++;
				}

				// Constante spéciale retournée par `SwapRemove` lorsque l'élément
				// supprimé était déjà le dernier (aucun swap n'a eu lieu).
				static constexpr uint32 kSwapRemoveNoSwap = 0xFFFFFFFFu;

				/**
				 * @fn SwapRemove
				 * @brief Retire la valeur `index` en O(1) : la dernière prend sa place, puis la dernière case
				 *        est détruite. L'ordre des valeurs change.
				 * @param index Ligne retirée, inférieure à Size() (assertion).
				 * @return L'ANCIENNE ligne de la valeur déplacée vers `index` (Size() d'avant moins 1), ou
				 *         kSwapRemoveNoSwap si `index` était la dernière.
				 */
				uint32 SwapRemove(uint32 index) noexcept {
					NKECS_ASSERT(index < mSize);
					const uint32 last = mSize - 1;

					if (index != last) {
						// Échange l'élément à supprimer avec le dernier.
						if (!mMeta->isZeroSize && mMeta->swapAt != nullptr) {
							mMeta->swapAt(At(index), At(last));
						} else if (!mMeta->isZeroSize) {
							// (25/11/2026, scripts) Composant trivial sans crochet : le dernier prend la
							// place de l'élément retiré (le dernier slot est abandonné juste après).
							::nkentseu::memory::NkMemCopy(At(index), At(last), mMeta->size);
						}
					}

					// Détruit le dernier élément (qui contient maintenant l'ancien élément
					// à supprimer, ou était déjà celui à supprimer).
					if (!mMeta->isZeroSize && mMeta->destruct != nullptr) {
						mMeta->destruct(At(last), 1);
					}

					// Décrémente la taille logique.
					--mSize;

					// Retourne l'index de l'élément déplacé, ou la constante spéciale.
					return (index != last) ? last : kSwapRemoveNoSwap;
				}

				/**
				 * @fn MoveFrom
				 * @brief Ajoute à la fin la valeur `srcIdx` de `srcPool`, déplacée (migration entre archétypes).
				 * @param srcPool Réserve du même type (assertion) ; sa case n'est PAS retirée ici.
				 * @param srcIdx  Ligne de la valeur source.
				 * @note L'appelant retire ensuite la case source (SwapRemove) pour finir la migration.
				 */
				void MoveFrom(NkComponentPool &srcPool, uint32 srcIdx) noexcept {
					NKECS_ASSERT(srcPool.mMeta == mMeta);
					if (mMeta->isZeroSize) {
						// Les tags ne consomment pas de mémoire.
						++mSize;
						return;
					}
					Reserve(mSize + 1);
					if (mMeta->moveConstruct != nullptr) {
						mMeta->moveConstruct(Slot(mSize), srcPool.At(srcIdx), 1);
					} else {
						// (25/11/2026, scripts) Composant trivial sans crochet : sans cette copie, la
						// migration d'archétype laissait l'emplacement NON initialisé.
						::nkentseu::memory::NkMemCopy(Slot(mSize), srcPool.At(srcIdx), mMeta->size);
					}
					++mSize;
				}

				/**
				 * @fn Clear
				 * @brief Détruit toutes les valeurs et remet la taille à zéro ; le bloc mémoire est gardé.
				 */
				void Clear() noexcept {
					if (!mMeta) {
						mSize = 0;
						return;
					}
					if (!mMeta->isZeroSize && mSize > 0 && mMeta->destruct != nullptr && mData != nullptr) {
						mMeta->destruct(mData, mSize);
					}
					mSize = 0;
				}

				/**
				 * @fn Shrink
				 * @brief Ramène la capacité à la taille : réalloue juste Size() valeurs (ou libère tout si vide).
				 * @note Sans effet pour une étiquette, une réserve sans métadonnées ou déjà ajustée.
				 */
				void Shrink() noexcept {
					if (!mMeta || mMeta->isZeroSize || mSize == mCapacity || mData == nullptr)
						return;
					if (mSize == 0) {
						nkentseu::memory::NkFree(mData);
						mData = nullptr;
						mCapacity = 0;
						return;
					}
					const usize bytes = static_cast<usize>(mSize) * mMeta->size;
					void *newData = nkentseu::memory::NkAlloc(static_cast<nk_size>(bytes), nullptr,
															  static_cast<nk_size>(mMeta->align));
					NKECS_ASSERT(newData != nullptr);
					if (mMeta->moveConstruct != nullptr) {
						mMeta->moveConstruct(newData, mData, mSize);
					} else {
						memory::NkMemCopy(newData, mData, bytes);
					}
					if (mMeta->destruct != nullptr) {
						mMeta->destruct(mData, mSize);
					}
					nkentseu::memory::NkFree(mData);
					mData = newData;
					mCapacity = mSize;
				}

				/**
				 * @fn Reserve
				 * @brief Garantit une capacité d'au moins `minCapacity` valeurs.
				 *
				 * Au besoin, un bloc aligné plus grand est alloué et les valeurs y sont déplacées (ou copiées
				 * octet par octet sans crochet). Les adresses obtenues avant deviennent invalides.
				 * @param minCapacity Capacité minimale voulue ; sans effet pour une étiquette.
				 */
				void Reserve(uint32 minCapacity) noexcept {
					if (!mMeta)
						return;
					// Les tags ne consomment pas de mémoire, inutile de réserver.
					if (mMeta->isZeroSize || minCapacity <= mCapacity) {
						return;
					}

					const uint32 newCap = GrowCapacity(mCapacity, minCapacity);
					const usize bytes = static_cast<usize>(newCap) * mMeta->size;

					// Allocation alignée selon les besoins du type.
					void *newData = nkentseu::memory::NkAlloc(static_cast<nk_size>(bytes), nullptr,
															  static_cast<nk_size>(mMeta->align));
					NKECS_ASSERT(newData != nullptr);

					if (mData != nullptr && mSize > 0) {
						// Déplacement ou copie des éléments existants vers le nouveau buffer.
						if (mMeta->moveConstruct != nullptr) {
							mMeta->moveConstruct(newData, mData, mSize);
						} else {
							// Fallback si moveConstruct absent : copie binaire.
							memory::NkMemCopy(newData, mData, static_cast<usize>(mSize) * mMeta->size);
						}

						// Destruction des anciens éléments (avant libération du buffer).
						// Note : pour les types trivialement destructibles, cette opération
						// peut être omise, mais `mMeta->destruct` la gère en interne.
						if (mMeta->destruct != nullptr) {
							mMeta->destruct(mData, mSize);
						}
					}

					// Libération de l'ancien buffer.
					if (mData != nullptr) {
						nkentseu::memory::NkFree(mData);
					}

					mData = newData;
					mCapacity = newCap;
				}

			private:
				// Position (en octets depuis le début du tampon) de `p` s'il pointe dans le tampon actuel, sinon
				// kNotInside.
				static constexpr usize kNotInside = ~static_cast<usize>(0);

				usize OffsetInside(const void *p) const noexcept {
					if (p == nullptr || mData == nullptr || mMeta == nullptr || mMeta->isZeroSize) {
						return kNotInside;
					}
					const uint8 *begin = static_cast<const uint8 *>(mData);
					const uint8 *end = begin + static_cast<usize>(mCapacity) * mMeta->size;
					const uint8 *q = static_cast<const uint8 *>(p);
					return (q >= begin && q < end) ? static_cast<usize>(q - begin) : kNotInside;
				}

				// Calcule la nouvelle capacité en appliquant une stratégie de croissance
				// géométrique (1.5x) jusqu'à atteindre `required`.
				static uint32 GrowCapacity(uint32 current, uint32 required) noexcept {
					uint32 cap = (current < 8u) ? 8u : current;
					while (cap < required) {
						cap += cap / 2u;
					}
					return cap;
				}

				// -----------------------------------------------------------------
				// Membres privés
				// -----------------------------------------------------------------
				const ComponentMeta *mMeta = nullptr; // Métadonnées du type stocké
				void *mData = nullptr;				  // Bloc mémoire aligné
				uint32 mSize = 0;					  // Nombre d'éléments actuellement présents
				uint32 mCapacity = 0;				  // Nombre maximal d'éléments avant réallocation
		};

	} // namespace ecs
} // namespace nkentseu
