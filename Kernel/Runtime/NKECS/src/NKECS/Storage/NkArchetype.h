/**
 * @file NkArchetype.h
 * @brief L'archétype : les entités d'une même signature de composants.
 * @details Un archétype représente une signature unique de composants.
 *          Il stocke toutes les entités partageant exactement le même ensemble de types.
 *
 *          Structure interne :
 *            - NkComponentMask     : bitset indiquant quels composants sont présents.
 *            - NkComponentPool[]   : un pool par type de composant (layout SoA).
 *            - entityIds[]         : tableau associant chaque ligne (row) à son NkEntityId.
 *
 *          Cycle de vie des entités et migration :
 *            1. Ajout ou retrait d'un composant → calcul du nouvel archétype cible.
 *            2. Migration : déplacement des données depuis l'archétype source vers la cible.
 *            3. Suppression dans la source par swap‑remove (O(1)).
 *            4. Mise à jour du NkEntityIndex (archetypeId + row).
 *
 *          Itération efficace :
 *            for each archetype matching query mask :
 *                for each row in archetype :
 *                    process(entityId, components...)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKECS/NkECSDefines.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKECS/Storage/NkComponentPool.h"
#include "NKMemory/NkAllocator.h" // pour nkentseu::memory::NkAlloc / NkAllocZero / NkFree
#include "NKMemory/NkUtils.h"	  // NkMemCopy

namespace nkentseu {
	namespace ecs {

		// =====================================================================
		// NkEntityRecord
		// =====================================================================
		/**
		 * @struct NkEntityRecord
		 * @brief La place d'une entité vivante dans le stockage : son archétype et sa ligne.
		 * @note Gardé par NkEntityIndex pour un accès en temps constant. kInvalidArchetypeId : entité sans
		 *       composant ; 0xFFFFFFFF : ligne invalide.
		 * @ingroup ECSStorage
		 */
		struct NkEntityRecord {
				/// @brief Identifiant de l'archétype où réside actuellement l'entité.
				NkArchetypeId archetypeId = kInvalidArchetypeId;

				/// @brief Index de la ligne dans les pools de cet archétype.
				/// La valeur 0xFFFFFFFFu sert de sentinelle "invalide".
				uint32 row = 0xFFFFFFFFu;
		};

		// =====================================================================
		// NkArchetype
		// =====================================================================
		/**
		 * @class NkArchetype
		 * @brief Les entités qui portent exactement la même combinaison de composants, rangées en colonnes :
		 *        une NkComponentPool par composant, une ligne par entité.
		 * @note Les lignes restent compactes : retirer une entité déplace la dernière ligne dans le trou
		 *       (RemoveEntity rend l'entité déplacée, que l'appelant réinscrit dans NkEntityIndex).
		 *       Non copiable, déplaçable. Exemples non compilés : Docs/exemples/Runtime/NKECS/a_compiler/NkArchetype.md
		 * @ingroup ECSStorage
		 */
		class NkArchetype {
			public:
				// -----------------------------------------------------------------
				// Constructeur
				// -----------------------------------------------------------------
				/// @brief Construit un archétype avec l'identifiant `id` et le masque `mask`.
				/// Pour chaque bit actif dans `mask`, une NkComponentPool est allouée
				/// et initialisée avec les métadonnées du type correspondant.
				explicit NkArchetype(NkArchetypeId id, const NkComponentMask &mask) noexcept : mId(id), mMask(mask) {
					// Récupération du registre global des types.
					NkTypeRegistry &reg = NkTypeRegistry::Global();
					mNumPools = 0;

					// Initialise toute la table inverse à la sentinelle "invalide".
					// La valeur d'invalide n'est PAS 0 (un index 0 est valide), donc un
					// simple `= {}` sur le membre serait incorrect : on remplit ici.
					for (uint32 i = 0; i < kMaxComponentTypes; ++i) {
						mPoolIndex[i] = kInvalidPoolIndex;
					}

					// Parcours de tous les bits actifs du masque.
					mask.ForEach([&](NkComponentId cid) {
						// Protection contre un dépassement de capacité (ne devrait pas arriver).
						if (mNumPools >= kMaxComponentTypes) {
							return;
						}

						// Récupération des métadonnées du composant (taille, alignement, etc.).
						const ComponentMeta *meta = reg.Get(cid);
						NKECS_ASSERT(meta != nullptr);

						// Stockage de l'ID et création de la pool associée.
						mPoolIds[mNumPools] = cid;
						mPools[mNumPools] = NkComponentPool(meta);

						// Table de correspondance inverse : ID → index dans le tableau local.
						mPoolIndex[cid] = mNumPools;

						// Incrémentation du nombre de pools gérées par cet archétype.
						++mNumPools;
					});
				}

				// -----------------------------------------------------------------
				// Destructeur
				// -----------------------------------------------------------------
				/// @brief Par défaut, les pools libèrent automatiquement leur mémoire.
				~NkArchetype() noexcept = default;

				// -----------------------------------------------------------------
				// Sémantique de copie interdite (ressources uniques)
				// -----------------------------------------------------------------
				/// @brief Copie interdite : un archétype possède ses blocs de composants.
				NkArchetype(const NkArchetype &) = delete;
				/// @brief Affectation par copie interdite, pour la même raison.
				NkArchetype &operator=(const NkArchetype &) = delete;

				// -----------------------------------------------------------------
				// Sémantique de déplacement autorisée (pour les conteneurs)
				// -----------------------------------------------------------------
				/// @brief Déplacement autorisé, pour le rangement dans les conteneurs.
				NkArchetype(NkArchetype &&) noexcept = default;
				/**
				 * @fn operator=
				 * @brief Affectation par déplacement (pools et entités passent à cet archétype).
				 * @return Référence sur cet archétype.
				 */
				NkArchetype &operator=(NkArchetype &&) noexcept = default;

				// -----------------------------------------------------------------
				// Accesseurs (lecture seule)
				// -----------------------------------------------------------------
				/**
				 * @fn Id
				 * @brief Le numéro de l'archétype dans le graphe.
				 * @return Ce numéro.
				 */
				[[nodiscard]] NkArchetypeId Id() const noexcept {
					return mId;
				}

				/**
				 * @fn Mask
				 * @brief La signature de l'archétype : l'ensemble de ses composants.
				 * @return Le masque.
				 */
				[[nodiscard]] const NkComponentMask &Mask() const noexcept {
					return mMask;
				}

				/**
				 * @fn Count
				 * @brief Le nombre d'entités (de lignes).
				 * @return Ce nombre.
				 */
				[[nodiscard]] uint32 Count() const noexcept {
					return mSize;
				}

				/**
				 * @fn Empty
				 * @brief Dit si l'archétype n'a aucune entité.
				 * @return true s'il est vide.
				 */
				[[nodiscard]] bool Empty() const noexcept {
					return mSize == 0;
				}

				/**
				 * @fn Has
				 * @brief Dit si un composant fait partie de l'archétype.
				 * @param cid Numéro du composant.
				 * @return true s'il est dans la signature.
				 */
				[[nodiscard]] bool Has(NkComponentId cid) const noexcept {
					return mMask.Has(cid);
				}

				/**
				 * @fn GetPool
				 * @brief La colonne (pool) d'un composant.
				 * @param cid Numéro du composant.
				 * @return La pool, ou nullptr si le composant n'est pas dans l'archétype.
				 */
				[[nodiscard]] NkComponentPool *GetPool(NkComponentId cid) noexcept {
					const uint32 idx = PoolIndex(cid);
					return (idx != kInvalidPoolIndex) ? &mPools[idx] : nullptr;
				}

				/**
				 * @fn GetPool
				 * @brief La colonne (pool) d'un composant, en lecture seule.
				 * @param cid Numéro du composant.
				 * @return La pool, ou nullptr si le composant n'est pas dans l'archétype.
				 */
				[[nodiscard]] const NkComponentPool *GetPool(NkComponentId cid) const noexcept {
					const uint32 idx = PoolIndex(cid);
					return (idx != kInvalidPoolIndex) ? &mPools[idx] : nullptr;
				}

				/**
				 * @fn GetEntity
				 * @brief L'entité d'une ligne.
				 * @param row Ligne, inférieure à Count() (assertion).
				 * @return L'identifiant de l'entité.
				 */
				[[nodiscard]] NkEntityId GetEntity(uint32 row) const noexcept {
					NKECS_ASSERT(row < mSize);
					return mEntityIds[row];
				}

				/**
				 * @fn Entities
				 * @brief Les entités de l'archétype, dans l'ordre des lignes.
				 * @return Une vue en lecture seule, valable jusqu'au prochain ajout ou retrait.
				 */
				[[nodiscard]] NkSpan<const NkEntityId> Entities() const noexcept {
					return {mEntityIds, mSize};
				}

				// -----------------------------------------------------------------
				// Mutations (ajout / suppression d'entités dans l'archétype)
				// -----------------------------------------------------------------

				/**
				 * @fn AddEntity
				 * @brief Ajoute une entité en dernière ligne, tous ses composants construits par défaut.
				 * @param id Entité ajoutée.
				 * @return Sa ligne.
				 */
				uint32 AddEntity(NkEntityId id) noexcept {
					const uint32 row = mSize;

					// Agrandissement du tableau d'identifiants si nécessaire.
					if (mSize >= mEntityCapacity) {
						GrowEntityArray();
					}

					// Stockage de l'identifiant à la fin.
					mEntityIds[mSize] = id;

					// Construction par défaut dans chaque pool de composants.
					for (uint32 i = 0; i < mNumPools; ++i) {
						mPools[i].PushDefault();
					}

					// Incrémentation de la taille logique.
					++mSize;
					return row;
				}

				/**
				 * @fn RemoveEntity
				 * @brief Retire une ligne en temps constant : la dernière ligne vient boucher le trou.
				 * @param row Ligne retirée, inférieure à Count() (assertion).
				 * @return L'entité déplacée vers `row`, à réinscrire dans NkEntityIndex ;
				 *         NkEntityId::Invalid() si `row` était la dernière ligne.
				 */
				NkEntityId RemoveEntity(uint32 row) noexcept {
					NKECS_ASSERT(row < mSize);

					const uint32 last = mSize - 1;
					NkEntityId swappedEntity = NkEntityId::Invalid();

					if (row != last) {
						// Swap‑remove dans chaque pool.
						for (uint32 i = 0; i < mNumPools; ++i) {
							mPools[i].SwapRemove(row);
						}

						// Mise à jour du tableau d'entités.
						mEntityIds[row] = mEntityIds[last];
						swappedEntity = mEntityIds[row];
					} else {
						// Cas où l'entité à supprimer est déjà la dernière.
						for (uint32 i = 0; i < mNumPools; ++i) {
							mPools[i].SwapRemove(row);
						}
					}

					// Réduction de la taille logique.
					--mSize;
					return swappedEntity;
				}

				/**
				 * @fn MigrateFrom
				 * @brief Fait passer une entité d'un autre archétype dans celui-ci, en dernière ligne.
				 *
				 * Les composants communs aux deux archétypes sont déplacés ; ceux qui manquent à la source sont
				 * construits par défaut ; ceux que cet archétype n'a pas restent dans la source.
				 * @param src      Archétype d'origine.
				 * @param srcRow   Ligne de l'entité dans `src`.
				 * @param entityId Entité déplacée.
				 * @return Sa ligne dans cet archétype.
				 * @note La ligne source n'est pas retirée : l'appelant le fait ensuite par src.RemoveEntity(srcRow).
				 */
				uint32 MigrateFrom(NkArchetype &src, uint32 srcRow, NkEntityId entityId) noexcept {
					const uint32 dstRow = mSize;

					// Agrandissement du tableau d'entités si nécessaire.
					if (mSize >= mEntityCapacity) {
						GrowEntityArray();
					}

					// Placement de l'identifiant.
					mEntityIds[mSize] = entityId;

					// Parcours de toutes les pools du présent archétype.
					for (uint32 i = 0; i < mNumPools; ++i) {
						const NkComponentId cid = mPoolIds[i];
						NkComponentPool *srcPool = src.GetPool(cid);

						if (srcPool != nullptr) {
							// Le composant existe dans la source → déplacement.
							mPools[i].MoveFrom(*srcPool, srcRow);
						} else {
							// Nouveau composant → construction par défaut.
							mPools[i].PushDefault();
						}
					}

					++mSize;
					return dstRow;
				}

				/**
				 * @fn ForEachRow
				 * @brief Appelle une fonction pour chaque ligne, dans l'ordre.
				 * @param fn Fonction appelée avec (uint32 ligne, NkEntityId entité) ; elle ne doit ni ajouter ni
				 *           retirer de ligne.
				 */
				template <typename Fn> void ForEachRow(Fn &&fn) const noexcept {
					for (uint32 row = 0; row < mSize; ++row) {
						fn(row, mEntityIds[row]);
					}
				}

				// -----------------------------------------------------------------
				// Accès typé aux composants
				// -----------------------------------------------------------------

				/**
				 * @fn GetComponent
				 * @brief Le composant T d'une ligne.
				 * @tparam T Type du composant.
				 * @param row Ligne.
				 * @return Le composant, ou nullptr si T n'est pas dans l'archétype.
				 */
				template <typename T> [[nodiscard]] T *GetComponent(uint32 row) noexcept {
					const NkComponentId cid = NkIdOf<T>();
					NkComponentPool *pool = GetPool(cid);
					if (pool == nullptr) {
						return nullptr;
					}
					return pool->AtTyped<T>(row);
				}

				/**
				 * @fn GetComponent
				 * @brief Le composant T d'une ligne, en lecture seule.
				 * @tparam T Type du composant.
				 * @param row Ligne.
				 * @return Le composant, ou nullptr si T n'est pas dans l'archétype.
				 */
				template <typename T> [[nodiscard]] const T *GetComponent(uint32 row) const noexcept {
					const NkComponentId cid = NkIdOf<T>();
					const NkComponentPool *pool = GetPool(cid);
					if (pool == nullptr) {
						return nullptr;
					}
					return pool->AtTyped<T>(row);
				}

				/**
				 * @fn ComponentData
				 * @brief La colonne entière des composants T, contiguë (Count() éléments).
				 * @tparam T Type du composant.
				 * @return Le début du tableau, ou nullptr si T n'est pas dans l'archétype.
				 */
				template <typename T> [[nodiscard]] T *ComponentData() noexcept {
					const NkComponentId cid = NkIdOf<T>();
					NkComponentPool *pool = GetPool(cid);
					if (pool == nullptr) {
						return nullptr;
					}
					return pool->Data<T>();
				}

				/**
				 * @fn SetComponent
				 * @brief Copie une valeur dans le composant T d'une ligne ; sans effet si T n'est pas dans l'archétype.
				 * @tparam T Type du composant.
				 * @param row   Ligne.
				 * @param value Valeur copiée.
				 */
				template <typename T> void SetComponent(uint32 row, const T &value) noexcept {
					T *ptr = GetComponent<T>(row);
					if (ptr != nullptr) {
						*ptr = value;
					}
				}

			private:
				// -----------------------------------------------------------------
				// Constante interne : index de pool invalide.
				// -----------------------------------------------------------------
				static constexpr uint32 kInvalidPoolIndex = 0xFFFFFFFFu;

				// Retourne l'index local de la pool correspondant à un ComponentId,
				// ou kInvalidPoolIndex si le composant n'est pas présent.
				[[nodiscard]] uint32 PoolIndex(NkComponentId cid) const noexcept {
					if (cid >= kMaxComponentTypes) {
						return kInvalidPoolIndex;
					}
					const uint32 idx = mPoolIndex[cid];
					// Double vérification : l'index doit être valide ET le bit présent dans le masque.
					return (idx != kInvalidPoolIndex && mMask.Has(cid)) ? idx : kInvalidPoolIndex;
				}

				// Agrandit dynamiquement le tableau `mEntityIds` (stratégie 1.5x).
				void GrowEntityArray() noexcept {
					const uint32 newCap = (mEntityCapacity < 8u) ? 8u : mEntityCapacity + mEntityCapacity / 2u;

					NkEntityId *newArr = static_cast<NkEntityId *>(
						nkentseu::memory::NkAlloc(static_cast<nk_size>(newCap) * sizeof(NkEntityId)));

					if (mEntityIds != nullptr) {
						memory::NkMemCopy(newArr, mEntityIds, mSize * sizeof(NkEntityId));
						nkentseu::memory::NkFree(mEntityIds);
					}

					mEntityIds = newArr;
					mEntityCapacity = newCap;
				}

				// -----------------------------------------------------------------
				// Membres de l'archétype
				// -----------------------------------------------------------------
				NkArchetypeId mId = kInvalidArchetypeId; // Identifiant unique
				NkComponentMask mMask = {};				 // Signature des composants
				uint32 mSize = 0;						 // Nombre d'entités vivantes

				// Pools de composants – une par type présent dans l'archétype.
				NkComponentPool mPools[kMaxComponentTypes] = {};
				NkComponentId mPoolIds[kMaxComponentTypes] = {}; // Tableau parallèle des IDs
				// Mapping ComponentId → index local. Initialisé à kInvalidPoolIndex
				// dans le constructeur (la sentinelle d'invalide est 0xFFFFFFFF, PAS 0,
				// donc un `= {}` ne conviendrait pas ici).
				uint32 mPoolIndex[kMaxComponentTypes];
				uint32 mNumPools = 0; // Nombre réel de pools

				// Tableau dynamique des identifiants d'entités (alloué séparément).
				NkEntityId *mEntityIds = nullptr;
				uint32 mEntityCapacity = 0;
		};

		// =====================================================================
		// NkEntityIndex
		// =====================================================================
		// Table de correspondance globale entité → (archétype, ligne).
		// Garantit un accès O(1) aux données de n'importe quelle entité.
		//
		// Elle gère également la génération (gen) pour détecter les "dangling
		// entities" : après destruction d'une entité, son ancien NkEntityId
		// devient automatiquement invalide car la génération ne correspond plus.
		// =====================================================================
		/**
		 * @class NkEntityIndex
		 * @brief La table des entités : pour chaque index, sa génération, s'il est vivant, et sa place
		 *        (archétype, ligne).
		 * @note Libérer une entité augmente la génération de son index : tous les anciens NkEntityId qui
		 *       la désignaient deviennent morts. Les index libérés sont repris en pile (le dernier libéré
		 *       d'abord). kMaxEntities index au plus.
		 * @ingroup ECSStorage
		 */
		class NkEntityIndex {
			public:
				// -----------------------------------------------------------------
				// Entrée de la table
				// -----------------------------------------------------------------
				/**
				 * @struct Entry
				 * @brief Une case de la table : place, génération (0 : jamais allouée) et vie.
				 */
				struct Entry {
						NkEntityRecord record; ///< Position actuelle (archétype + ligne)
						uint32 gen = 0;		   ///< Génération courante (0 = jamais allouée)
						bool alive = false; ///< Vrai tant que l'entité est vivante.
				};

				// -----------------------------------------------------------------
				// Allocation d'un nouvel identifiant d'entité
				// -----------------------------------------------------------------
				/**
				 * @fn Allocate
				 * @brief Donne un identifiant d'entité vivante, sans place (record vide).
				 * @return Un index libéré repris avec sa génération courante, sinon un index neuf de génération 1 ;
				 *         NkEntityId::Invalid() si kMaxEntities index sont déjà pris.
				 */
				[[nodiscard]] NkEntityId Allocate() noexcept {
					// Réutilisation d'un index précédemment libéré.
					if (!mFreeList.Empty()) {
						const uint32 idx = mFreeList.Back();
						mFreeList.PopBack();

						Entry &e = mEntries[idx];
						e.alive = true;
						e.record = {}; // Sera renseigné lors de l'ajout dans un archétype
						return {idx, e.gen};
					}

					// Aucun index libre → on étend le tableau.
					if (mNumEntries >= kMaxEntities) {
						return NkEntityId::Invalid(); // Capacité maximale atteinte
					}

					const uint32 idx = mNumEntries;
					++mNumEntries;

					// Agrandissement du tableau si nécessaire.
					GrowIfNeeded();

					Entry &e = mEntries[idx];
					e.gen = 1u; // Première génération (0 est réservée à "invalide")
					e.alive = true;
					e.record = {};

					return {idx, e.gen};
				}

				// -----------------------------------------------------------------
				// Libération d'une entité
				// -----------------------------------------------------------------
				/**
				 * @fn Free
				 * @brief Libère une entité : sa génération augmente et son index redevient disponible.
				 * @param id Entité libérée ; sans effet si elle n'est pas vivante.
				 * @note Ne touche pas aux archétypes : l'appelant a déjà retiré la ligne.
				 */
				void Free(NkEntityId id) noexcept {
					if (!IsAlive(id)) {
						return;
					}

					Entry &e = mEntries[id.index];
					e.alive = false;
					++e.gen; // Invalide tous les anciens NkEntityId pointant ici
					e.record = {};

					// Ajout de l'index dans la free list pour une future allocation.
					mFreeList.PushBack(id.index);
				}

				// -----------------------------------------------------------------
				// Test de validité d'un identifiant
				// -----------------------------------------------------------------
				/**
				 * @fn IsAlive
				 * @brief Dit si un identifiant désigne une entité vivante.
				 * @param id Identifiant testé.
				 * @return true s'il est valide, dans la table, vivant et de la génération courante.
				 */
				[[nodiscard]] bool IsAlive(NkEntityId id) const noexcept {
					if (!id.IsValid() || id.index >= mNumEntries) {
						return false;
					}
					const Entry &e = mEntries[id.index];
					return e.alive && (e.gen == id.gen);
				}

				// -----------------------------------------------------------------
				// Accès à l'enregistrement de position
				// -----------------------------------------------------------------
				/**
				 * @fn GetRecord
				 * @brief La place d'une entité vivante, modifiable.
				 * @param id Entité.
				 * @return Son enregistrement, ou nullptr si elle n'est pas vivante.
				 */
				[[nodiscard]] NkEntityRecord *GetRecord(NkEntityId id) noexcept {
					if (!IsAlive(id)) {
						return nullptr;
					}
					return &mEntries[id.index].record;
				}

				/**
				 * @fn GetRecord
				 * @brief La place d'une entité vivante, en lecture seule.
				 * @param id Entité.
				 * @return Son enregistrement, ou nullptr si elle n'est pas vivante.
				 */
				[[nodiscard]] const NkEntityRecord *GetRecord(NkEntityId id) const noexcept {
					if (!IsAlive(id)) {
						return nullptr;
					}
					return &mEntries[id.index].record;
				}

				// -----------------------------------------------------------------
				// Mise à jour de la position d'une entité
				// -----------------------------------------------------------------
				/**
				 * @fn SetRecord
				 * @brief Enregistre la nouvelle place d'une entité (après un ajout, une migration ou un swap-remove).
				 * @param id          Entité ; sans effet si elle n'est pas vivante.
				 * @param archetypeId Son archétype.
				 * @param row         Sa ligne dans cet archétype.
				 */
				void SetRecord(NkEntityId id, NkArchetypeId archetypeId, uint32 row) noexcept {
					if (!IsAlive(id)) {
						return;
					}
					Entry &e = mEntries[id.index];
					e.record.archetypeId = archetypeId;
					e.record.row = row;
				}

				// -----------------------------------------------------------------
				// Statistiques
				// -----------------------------------------------------------------
				/**
				 * @fn AliveCount
				 * @brief Le nombre d'entités vivantes.
				 * @return Index pris moins index libérés.
				 */
				[[nodiscard]] uint32 AliveCount() const noexcept {
					return mNumEntries - static_cast<uint32>(mFreeList.Size());
				}

				// (25/11/2026) CONTRE-ÉPREUVE SEULEMENT (tests/test_free_list.cpp) : 256 rend
				// l'ancienne liste plafonnée, 0 (défaut) la liste qui grandit.
				/**
				 * @fn SetLegacyFreeListCap
				 * @brief Pour la contre-épreuve du banc test_free_list seulement : rétablit l'ancienne liste des
				 *        index libres, plafonnée.
				 * @param cap 256 : l'ancienne liste plafonnée ; 0 (défaut) : la liste qui grandit.
				 */
				void SetLegacyFreeListCap(uint32 cap) noexcept {
					mFreeList.legacyCap = cap;
				}

				// -----------------------------------------------------------------
				// Constructeur par défaut
				// -----------------------------------------------------------------
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkEntityIndex() noexcept = default;

				// -----------------------------------------------------------------
				// Destructeur (libération du tableau dynamique)
				// -----------------------------------------------------------------
				/// @brief Libère la table des entrées.
				~NkEntityIndex() noexcept {
					nkentseu::memory::NkFree(mEntries);
				}

				// -----------------------------------------------------------------
				// Copie interdite (possède un tableau dynamique unique).
				// -----------------------------------------------------------------
				/// @brief Copie interdite : la table possède un tableau dynamique unique.
				NkEntityIndex(const NkEntityIndex &) = delete;
				/// @brief Affectation par copie interdite, pour la même raison.
				NkEntityIndex &operator=(const NkEntityIndex &) = delete;

				// -----------------------------------------------------------------
				// Déplacement : transfère la propriété de `mEntries` et neutralise
				// la source pour éviter le double-free dans son destructeur.
				// -----------------------------------------------------------------
				/// @brief Déplacement : prend le tableau de l'autre table et la laisse vide, pour que son destructeur
				///        ne libère rien.
				/// @param other Table source, vide après l'appel.
				NkEntityIndex(NkEntityIndex &&other) noexcept
					: mEntries(other.mEntries), mNumEntries(other.mNumEntries), mCapacity(other.mCapacity),
					  mFreeList(static_cast<FreeList &&>(other.mFreeList)) { // la liste a un tas (25/11) : déplacée
					other.mEntries = nullptr;
					other.mNumEntries = 0;
					other.mCapacity = 0;
					other.mFreeList = FreeList{};
				}

				/**
				 * @fn operator=
				 * @brief Affectation par déplacement : libère la table courante et prend celle de `other`.
				 * @param other Table déplacée, laissée vide.
				 * @return Référence sur cette table.
				 */
				NkEntityIndex &operator=(NkEntityIndex &&other) noexcept {
					if (this != &other) {
						nkentseu::memory::NkFree(mEntries);

						mEntries = other.mEntries;
						mNumEntries = other.mNumEntries;
						mCapacity = other.mCapacity;
						mFreeList = static_cast<FreeList &&>(other.mFreeList); // déplacée (25/11)

						other.mEntries = nullptr;
						other.mNumEntries = 0;
						other.mCapacity = 0;
						other.mFreeList = FreeList{};
					}
					return *this;
				}

			private:
				// -----------------------------------------------------------------
				// FreeList interne
				// -----------------------------------------------------------------
				// Stocke les indices libérés pour une réutilisation rapide (une pile :
				// le dernier libéré est le premier repris).
				//
				// (25/11/2026) LA LISTE GRANDIT. Avant, c'était un tableau
				// fixe de 256 places, et au-delà « l'index est simplement perdu. Cela
				// n'affecte pas la correction » : c'était FAUX. Mesuré (tests/test_free_list.cpp,
				// binaire d'avant) : 1 000 entités créées puis détruites laissaient
				// EntityCount() à 744 (AliveCount compte les perdus comme vivants) ; 2 000
				// tours de 1 000 créations et destructions atteignaient kMaxEntities au tour
				// 1 409, et CreateEntity rendait Invalid. Un monde ouvert qui charge et
				// décharge ses cellules y arrive.
				// Désormais : les 256 premières places restent EN LIGNE (sans allocation,
				// le cas courant), les suivantes vont sur le tas, qui double. Sous 256
				// indices en attente, rien ne change : même pile, même ordre, mêmes
				// générations (f3 du banc : l'empreinte du binaire d'avant).
				// `legacyCap` (0 par défaut) rend l'ANCIENNE liste plafonnée : il ne sert
				// qu'à la contre-épreuve du banc (NkWorld::SetLegacyFreeListCap).
				struct FreeList {
						static constexpr uint32 kCapacity = 256; // les places en ligne
						uint32 data[kCapacity] = {};
						uint32 size = 0;
						uint32 *heap = nullptr; // les indices au-delà des 256 premiers
						uint32 heapCapacity = 0;
						uint32 legacyCap = 0; // contre-épreuve : 256 = l'ancienne liste

						FreeList() noexcept = default;

						~FreeList() noexcept {
							nkentseu::memory::NkFree(heap);
						}

						FreeList(const FreeList &) = delete;
						FreeList &operator=(const FreeList &) = delete;

						FreeList(FreeList &&o) noexcept {
							Take(o);
						}

						/**
						 * @fn operator=
						 * @brief Affectation par déplacement : libère le tas courant et prend le contenu de `o`.
						 * @param o Liste déplacée, laissée vide.
						 * @return Référence sur cette liste.
						 */
						FreeList &operator=(FreeList &&o) noexcept {
							if (this != &o) {
								nkentseu::memory::NkFree(heap);
								heap = nullptr;
								heapCapacity = 0;
								Take(o);
							}
							return *this;
						}

						/**
						 * @fn Take
						 * @brief Prend le contenu de `o` (places en ligne, tas, plafond de contre-épreuve).
						 * @param o Liste qui repart vide, son plafond de contre-épreuve compris ; son tas n'est
						 *          pas libéré, il change de propriétaire.
						 */
						void Take(FreeList &o) noexcept {
							for (uint32 i = 0; i < kCapacity; ++i) {
								data[i] = o.data[i];
							}
							size = o.size;
							heap = o.heap;
							heapCapacity = o.heapCapacity;
							legacyCap = o.legacyCap;
							o.size = 0;
							o.heap = nullptr;
							o.heapCapacity = 0;
							o.legacyCap = 0;
						}

						/**
						 * @fn PushBack
						 * @brief Empile un index libéré : 256 places en ligne, puis un tas qui double.
						 * @param v Index libéré ; perdu seulement si le tas ne peut grandir ou sous le plafond de
						 *          contre-épreuve atteint.
						 */
						void PushBack(uint32 v) noexcept {
							if (legacyCap != 0u && size >= legacyCap) {
								return; // l'ancienne liste (contre-épreuve) : l'index est perdu
							}
							if (size < kCapacity) {
								data[size] = v;
								++size;
								return;
							}
							const uint32 k = size - kCapacity;
							if (k >= heapCapacity) {
								const uint32 newCap = heapCapacity < kCapacity ? kCapacity : heapCapacity * 2u;
								uint32 *newHeap = static_cast<uint32 *>(
									nkentseu::memory::NkAlloc(static_cast<nk_size>(newCap) * sizeof(uint32)));
								if (newHeap == nullptr) {
									return; // plus de mémoire : l'index est perdu, comme avant
								}
								for (uint32 i = 0; i < k; ++i) {
									newHeap[i] = heap[i];
								}
								nkentseu::memory::NkFree(heap);
								heap = newHeap;
								heapCapacity = newCap;
							}
							heap[k] = v;
							++size;
						}

						/**
						 * @fn Back
						 * @brief Le dernier index empilé, sans le retirer.
						 * @return Cet index ; la liste ne doit pas être vide.
						 */
						[[nodiscard]] uint32 Back() const noexcept {
							return size <= kCapacity ? data[size - 1] : heap[size - 1 - kCapacity];
						}

						/**
						 * @fn PopBack
						 * @brief Retire le dernier index empilé ; sans effet sur une liste vide.
						 */
						void PopBack() noexcept {
							if (size > 0) {
								--size;
							}
						}

						/**
						 * @fn Empty
						 * @brief Dit si aucun index n'attend.
						 * @return true si la liste est vide.
						 */
						[[nodiscard]] bool Empty() const noexcept {
							return size == 0;
						}

						/**
						 * @fn Size
						 * @brief Le nombre d'index en attente.
						 * @return Ce nombre.
						 */
						[[nodiscard]] uint32 Size() const noexcept {
							return size;
						}
				};

				// Agrandit le tableau d'entrées (stratégie de croissance 1.5x).
				void GrowIfNeeded() noexcept {
					if (mNumEntries <= mCapacity) {
						return;
					}

					const uint32 newCap = (mCapacity < 64u) ? 64u : mCapacity + mCapacity / 2u;

					// NkAllocZero assure l'initialisation à zéro (équivalent du `()` ci-dessus).
					// Entry est trivialement constructible depuis un buffer zéroté
					// (record par défaut, gen=0, alive=false).
					Entry *newArr = static_cast<Entry *>(
						nkentseu::memory::NkAllocZero(static_cast<nk_size>(newCap), sizeof(Entry)));

					if (mEntries != nullptr) {
						memory::NkMemCopy(newArr, mEntries, mCapacity * sizeof(Entry));
						nkentseu::memory::NkFree(mEntries);
					}

					mEntries = newArr;
					mCapacity = newCap;
				}

				Entry *mEntries = nullptr; // Tableau dynamique des entrées
				uint32 mNumEntries = 0;	   // Nombre d'entrées logiques allouées
				uint32 mCapacity = 0;	   // Capacité actuelle du tableau

				FreeList mFreeList; // Liste des indices libérés
		};

	} // namespace ecs
} // namespace nkentseu
