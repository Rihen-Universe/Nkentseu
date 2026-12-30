/**
 * @file NkEntitySerialization.h
 * @brief La sérialisation des entités et du monde dans une archive, références d'entités comprises (écrites en
 *        identifiants locaux au fichier, recousues au chargement).
 * @details MODULE : NKECS (Runtime)
 *
 *          DESCRIPTION (finition Phase 4/5 du chantier NKReflection) :
 *            Sérialisation au NIVEAU ENTITÉ et NIVEAU MONDE. Au-dessus de la
 *            sérialisation par composant (NkJsonSerialization.h + pont P4), ce fichier
 *            sait :
 *              - SerializeEntity   : parcourir le masque de composants d'une entité,
 *                                    écrire chaque composant réfléchi dans un sous-archive
 *                                    nommé par le nom du composant.
 *              - DeserializeEntity : recréer les composants d'une entité depuis un archive
 *                                    (retrouve le ComponentId par nom, ajoute le composant
 *                                    type-erased, appelle le hook deserialize).
 *              - SerializeWorld / DeserializeWorld : toutes les entités vivantes,
 *                                    base d'une sauvegarde de scène (.nkscene).
 *
 *            PRINCIPE DE PARCOURS DU MASQUE
 *
 *            Une entité réside dans un archétype (signature = NkComponentMask). On obtient
 *            son NkEntityRecord (archetypeId, row) via NkWorld::EntityIndex().GetRecord,
 *            l'archétype via NkWorld::Graph().Get(archetypeId), puis on itère les bits
 *            actifs du masque de l'archétype via NkComponentMask::ForEach(fn). Pour chaque
 *            ComponentId présent : on récupère le ComponentMeta (NkTypeRegistry), le
 *            pointeur brut du composant (archetype->GetPool(cid)->At(row)) et son hook
 *            serialize (branché par NkRegisterComponentReflection<T>()).
 *
 *            AJOUT TYPE-ERASED D'UN COMPOSANT (désérialisation)
 *
 *            NkWorld::Add<T> est template. Pour ajouter un composant connu seulement par
 *            son ComponentId (lu dans l'archive), on réplique la mécanique d'archétype
 *            sans T : transition d'archétype (Graph().AddComponent), migration des pools
 *            existantes (NkArchetype::MigrateFrom) et construction par défaut du nouveau
 *            composant (NkComponentPool::PushDefault via MigrateFrom). C'est exactement ce
 *            que fait AddImpl, mais piloté par cid. Le ComponentMeta du type DOIT déjà
 *            exister (le type a été enregistré au moins une fois : garanti par l'appel à
 *            NkRegisterComponentReflection<T>() côté contenu, et indispensable pour
 *            construire l'archétype). On documente cette précondition.
 *
 *            Zero-STL : NkArchive / NkString / NKMemory uniquement.
 * @ingroup ECSReflection
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKECS_SERIALIZATION_NKENTITYSERIALIZATION_H
#define NKECS_SERIALIZATION_NKENTITYSERIALIZATION_H

// -------------------------------------------------------------------------
// SECTION 1 : DEPENDANCES (zero-STL, zero-Noge)
// -------------------------------------------------------------------------

#include "NKECS/NkECSDefines.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKECS/Storage/NkArchetype.h"
#include "NKECS/Storage/NkArchetypeGraph.h"
#include "NKECS/World/NkWorld.h"
#include "NKECS/Serialization/NkJsonSerialization.h" // SerializeComponentMeta...

#include "NKSerialization/NkArchive.h"

#include "NKReflection/NkClass.h"
#include "NKReflection/NkProperty.h"
#include "NKReflection/NkType.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace ecs {
		namespace serialization {

			// =====================================================================
			// 0. HELPERS INTERNES (résolution par nom + accès type-erased)
			// =====================================================================

			/**
			 * @fn FindComponentIdByName
			 * @brief Retrouve le ComponentId d'un composant à partir de son nom
			 *        (tel que stocké dans ComponentMeta.name, posé par NK_COMPONENT).
			 * @param name Nom cherché (nul : introuvable).
			 * @return Le ComponentId, ou kInvalidComponentId si introuvable.
			 *
			 * @note Recherche linéaire sur les types enregistrés (registre global).
			 *       Acceptable : la (dé)sérialisation de scène n'est pas un chemin
			 *       chaud, et le nombre de types de composants reste modeste.
			 */
			NKECS_INLINE NkComponentId FindComponentIdByName(const nk_char *name) noexcept {
				if (!name) {
					return kInvalidComponentId;
				}
				NkTypeRegistry &reg = NkTypeRegistry::Global();
				const uint32 count = reg.Count();
				for (uint32 id = 0; id < count; ++id) {
					const ComponentMeta *meta = reg.Get(id);
					if (meta && meta->name && ::nkentseu::NkStringView(meta->name) == ::nkentseu::NkStringView(name)) {
						return meta->id;
					}
				}
				return kInvalidComponentId;
			}

			/**
			 * @fn GetComponentRaw
			 * @brief Pointeur brut (void*) vers l'instance du composant `cid` porté
			 *        par l'entité `id` dans le monde `world`.
			 * @param world Monde de l'entité.
			 * @param id    Entité.
			 * @param cid   Numéro du composant.
			 * @return Adresse de l'instance, ou nullptr si l'entité ne porte pas ce
			 *         composant (ou si c'est un tag de taille nulle).
			 */
			NKECS_INLINE void *GetComponentRaw(NkWorld &world, NkEntityId id, NkComponentId cid) noexcept {
				const NkEntityRecord *rec = world.EntityIndex().GetRecord(id);
				if (!rec || rec->archetypeId == kInvalidArchetypeId) {
					return nullptr;
				}
				NkArchetype *arch = world.Graph().Get(rec->archetypeId);
				if (!arch || !arch->Has(cid)) {
					return nullptr;
				}
				NkComponentPool *pool = arch->GetPool(cid);
				if (!pool) {
					return nullptr;
				}
				return pool->At(rec->row);
			}

			/**
			 * @fn AddComponentByIdRaw
			 * @brief Ajoute le composant identifié par `cid` à l'entité `id` (type-
			 *        erased) et retourne le pointeur brut de la nouvelle instance
			 *        (construite par défaut). No-op si déjà présent (retourne
			 *        l'existant).
			 *
			 * @note Précondition : le ComponentMeta de `cid` doit être enregistré
			 *       (taille/align/ctor connus) : sinon impossible de construire
			 *       l'archétype. Pour les composants réfléchis, c'est garanti par
			 *       NkRegisterComponentReflection<T>() (appelé au chargement du type).
			 *
			 * @note Réplique fidèlement NkWorld::AddImpl mais piloté par cid :
			 *       transition d'archétype (Graph().AddComponent / GetOrCreate),
			 *       migration des composants communs (MigrateFrom), puis le nouveau
			 *       composant est PushDefault par MigrateFrom (construction par défaut).
			 * @param world Monde de l'entité.
			 * @param id    Entité vivante.
			 * @param cid   Numéro du composant à ajouter.
			 * @return Adresse de l'instance (neuve ou existante) ; nullptr si `cid` est invalide ou sans
			 *         métadonnées, si l'entité est morte, ou pour un tag de taille nulle.
			 */
			NKECS_INLINE void *AddComponentByIdRaw(NkWorld &world, NkEntityId id, NkComponentId cid) noexcept {
				if (cid == kInvalidComponentId) {
					return nullptr;
				}
				// Le meta doit exister (sinon NkArchetype ne saura pas construire la pool).
				const ComponentMeta *meta = NkTypeRegistry::Global().Get(cid);
				if (!meta) {
					return nullptr;
				}

				NkEntityRecord *rec = world.EntityIndex().GetRecord(id);
				if (!rec) {
					return nullptr; // entité morte / invalide
				}

				NkArchetypeGraph &graph = world.Graph();

				// CAS 1 : composant déjà présent -> retourne l'existant.
				if (rec->archetypeId != kInvalidArchetypeId) {
					NkArchetype *arch = graph.Get(rec->archetypeId);
					if (arch && arch->Has(cid)) {
						return arch->GetPool(cid) ? arch->GetPool(cid)->At(rec->row) : nullptr;
					}
				}

				// CAS 2 : nouveau composant -> migration d'archétype.
				const NkArchetypeId oldArchId = rec->archetypeId;
				const uint32 oldRow = rec->row;

				NkComponentMask single;
				single.Set(cid);

				const NkArchetypeId newArchId =
					(oldArchId == kInvalidArchetypeId) ? graph.GetOrCreate(single) : graph.AddComponent(oldArchId, cid);

				NkArchetype *newArch = graph.Get(newArchId);
				if (!newArch) {
					return nullptr;
				}

				uint32 newRow = 0;
				if (oldArchId != kInvalidArchetypeId) {
					NkArchetype *oldArch = graph.Get(oldArchId);
					newRow = newArch->MigrateFrom(*oldArch, oldRow, id);

					const NkEntityId swapped = oldArch->RemoveEntity(oldRow);
					if (swapped.IsValid()) {
						world.EntityIndex().SetRecord(swapped, oldArchId, oldRow);
					}
				} else {
					newRow = newArch->AddEntity(id);
				}

				world.EntityIndex().SetRecord(id, newArchId, newRow);

				NkComponentPool *pool = newArch->GetPool(cid);
				return pool ? pool->At(newRow) : nullptr;
			}

			// =====================================================================
			// 1. SERIALISATION D'UNE ENTITÉ
			// =====================================================================
			/**
			 * @fn SerializeEntity
			 * @brief Sérialise tous les composants RÉFLÉCHIS d'une entité dans `ar`.
			 *
			 * Pour chaque ComponentId présent dans le masque de l'archétype de
			 * l'entité (parcours via NkComponentMask::ForEach), on récupère le
			 * ComponentMeta ; s'il porte un hook serialize (composant réfléchi
			 * enregistré via NkRegisterComponentReflection<T>()), on sérialise son
			 * instance dans un SOUS-ARCHIVE nommé par le nom du composant, puis on
			 * attache ce sous-archive à `ar` sous cette clé.
			 *
			 * @param world Monde de l'entité.
			 * @param id    Entité à écrire.
			 * @param ar    Archive qui reçoit une clé par composant réfléchi.
			 * @return true si l'entité est vivante et a été parcourue, false sinon.
			 *         Les composants sans réflexion sont silencieusement sautés.
			 */
			NKECS_INLINE nk_bool SerializeEntity(NkWorld &world, NkEntityId id, ::nkentseu::NkArchive &ar) noexcept {
				const NkEntityRecord *rec = world.EntityIndex().GetRecord(id);
				if (!rec) {
					return false; // entité morte / invalide
				}
				if (rec->archetypeId == kInvalidArchetypeId) {
					return true; // entité vivante mais sans composant : archive vide OK
				}
				NkArchetype *arch = world.Graph().Get(rec->archetypeId);
				if (!arch) {
					return false;
				}
				const uint32 row = rec->row;

				arch->Mask().ForEach([&](NkComponentId cid) {
					const ComponentMeta *meta = NkTypeRegistry::Global().Get(cid);
					if (!meta || !meta->serialize) {
						return; // composant non réfléchi : sauté
					}
					NkComponentPool *pool = arch->GetPool(cid);
					if (!pool) {
						return;
					}
					const void *comp = pool->At(row);
					// Les tags (taille nulle) renvoient nullptr : on les ignore ici
					// (rien à sérialiser dans leur contenu). Leur présence pourrait
					// être encodée par une clé vide ; reporté.
					if (!comp) {
						return;
					}
					::nkentseu::NkArchive sub;
					meta->serialize(comp, sub);
					ar.SetObject(::nkentseu::NkStringView(meta->name), sub);
				});

				return true;
			}

			// =====================================================================
			// 2. DESERIALISATION D'UNE ENTITÉ
			// =====================================================================
			/**
			 * @fn DeserializeEntity
			 * @brief Reconstruit les composants d'une entité depuis `ar`.
			 *
			 * Pour chaque clé de l'archive (un sous-objet par composant, nommé par le
			 * nom du composant) : on retrouve le ComponentId par nom, on ajoute le
			 * composant à l'entité (type-erased) et on appelle son hook deserialize
			 * sur l'instance fraîchement créée.
			 *
			 * @return true si l'entité est vivante, false sinon. Les clés ne
			 *         correspondant à aucun composant réfléchi connu sont sautées.
			 *
			 * @note Pré-requis : les TYPES des composants présents dans l'archive
			 *       doivent avoir été enregistrés (NkRegisterComponentReflection<T>())
			 *       AVANT l'appel, sinon FindComponentIdByName échoue (type inconnu).
			 * @param world Monde de l'entité.
			 * @param id    Entité vivante qui reçoit les composants.
			 * @param ar    Archive de l'entité (un sous-objet par composant).
			 */
			NKECS_INLINE nk_bool DeserializeEntity(NkWorld &world, NkEntityId id,
												   const ::nkentseu::NkArchive &ar) noexcept {
				if (!world.EntityIndex().GetRecord(id)) {
					return false; // entité morte
				}

				const ::nkentseu::NkVector<::nkentseu::NkArchiveEntry> &entries = ar.Entries();
				for (nk_size i = 0; i < entries.Size(); ++i) {
					const ::nkentseu::NkArchiveEntry &e = entries[i];
					if (!e.node.IsObject()) {
						continue; // on n'attend que des sous-objets {composant: {...}}
					}
					const NkComponentId cid = FindComponentIdByName(e.key.CStr());
					if (cid == kInvalidComponentId) {
						continue; // type inconnu (pas enregistré) : sauté
					}
					const ComponentMeta *meta = NkTypeRegistry::Global().Get(cid);
					if (!meta || !meta->deserialize) {
						continue; // composant non réfléchi : sauté
					}

					// Ajoute (ou récupère) le composant puis remplit ses champs.
					void *comp = AddComponentByIdRaw(world, id, cid);
					if (!comp) {
						continue; // tag (taille nulle) ou échec : rien à remplir
					}
					// Le sous-objet est e.node.object (copie via GetObject pour rester
					// dans l'API publique const-correcte).
					::nkentseu::NkArchive sub;
					if (ar.GetObject(e.key.View(), sub)) {
						meta->deserialize(comp, sub);
					}
				}
				return true;
			}

			// =====================================================================
			// 2 bis. LES RÉFÉRENCES D'ENTITÉS : UNE TABLE DE CORRESPONDANCE (27/11/2026)
			// =====================================================================
			// Un NkEntityId (index, génération) ne vaut que dans le monde qui l'a donné : relu tel quel dans un
			// autre monde, il désigne une AUTRE entité, ou aucune. Décision du coordinateur (27/11) : comme les
			// fileID d'Unity ou les références internes d'un paquet Unreal, un NkEntityId sérialisé s'écrit comme
			// un identifiant LOCAL au fichier (1..N, le rang de l'entité dans le fichier ; 0 = nul) : {"ref": local}
			// pour un champ, {"refs": [...]} pour un tableau NkEntityId[K]. Au chargement, chaque identifiant local
			// reçoit l'entité NEUVE du monde qui charge ; une référence vers une entité hors du fichier devient
			// nulle, avec un avertissement : jamais un index brut d'un autre monde.
			// Les champs sont trouvés par la réflexion : une propriété du type NkEntityId (NkTypeOf<NkEntityId>(),
			// le type réel ; NkReflectBridge le donne aussi aux champs NK_REFLECT NK_FieldType_Entity_ID), un tableau
			// NkEntityId[K] (K <= 64 : NkChildren), et les sous-structures réfléchies (descente bornée à 8).
			// NE PAS donner de classe de réflexion à NkEntityId : NkReflectSerializer écrirait alors (index, gen)
			// BRUTS, et tout lecteur sans table (le prefab, ComponentMeta::deserialize seul) les relirait tels quels.
			// Aujourd'hui il ne sait pas l'écrire : le champ est absent de l'archive du hook, nul à la relecture.

			/**
			 * @struct NkEntityRefStats
			 * @brief Le compte d'une (dé)sérialisation de références.
			 */
			struct NkEntityRefStats {
					uint32 linked = 0; ///< vers une entité du fichier (écrites, ou recousues à la relecture)
					uint32 nulls = 0;  ///< nulles dès le départ
					uint32 outsideFile =
						0; ///< vers une entité hors du fichier (ou brutes, illisibles) : rendues NULLES
			};

			/**
			 * @class NkEntityRefWriter
			 * @brief Écriture : entité du monde -> identifiant local (son rang dans le fichier, 1..N ; 0 = hors du
			 * fichier).
			 */
			class NkEntityRefWriter {
				public:
					/**
					 * @fn Add
					 * @brief Inscrit une entité dans le fichier et rend son identifiant local.
					 * @param e Entité du monde qui écrit.
					 * @return Son identifiant local (1..N), le même si elle est déjà inscrite ; 0 si `e` est invalide.
					 */
					uint32 Add(NkEntityId e) noexcept {
						if (!e.IsValid()) {
							return 0u;
						}
						const uint32 already = Local(e);
						if (already != 0u) {
							return already;
						}
						if (e.index >= static_cast<uint32>(mLocal.Size())) {
							mLocal.Resize(static_cast<nk_size>(e.index) + 1u, 0u);
							mGen.Resize(static_cast<nk_size>(e.index) + 1u, 0u);
						}
						++mCount;
						mLocal[e.index] = mCount;
						mGen[e.index] = e.gen;
						return mCount;
					}

					/**
					 * @fn Local
					 * @brief L'identifiant local d'une entité déjà inscrite, sans rien inscrire.
					 * @param e Entité du monde qui écrit.
					 * @return Son identifiant local, ou 0 si elle n'est pas dans le fichier (ou d'une autre
					 * génération).
					 */
					[[nodiscard]] uint32 Local(NkEntityId e) const noexcept {
						if (!e.IsValid() || e.index >= static_cast<uint32>(mLocal.Size()) || mGen[e.index] != e.gen) {
							return 0u;
						}
						return mLocal[e.index];
					}

					/**
					 * @fn Count
					 * @brief Le nombre d'entités inscrites.
					 * @return Ce nombre, qui est aussi le plus grand identifiant local donné.
					 */
					[[nodiscard]] uint32 Count() const noexcept {
						return mCount;
					}

				private:
					::nkentseu::NkVector<uint32> mLocal; // par index d'entité
					::nkentseu::NkVector<uint32> mGen;
					uint32 mCount = 0u;
			};

			/**
			 * @class NkEntityRefReader
			 * @brief Lecture : identifiant local du fichier -> entité NEUVE du monde qui charge.
			 */
			class NkEntityRefReader {
				public:
					/**
					 * @fn Reserve
					 * @brief Prépare la table pour les entités du fichier, toutes encore sans entité neuve.
					 * @param n Nombre d'entités du fichier.
					 */
					void Reserve(nk_size n) noexcept {
						mNewIds.Resize(n, NkEntityId::Invalid());
					}

					/**
					 * @fn Assign
					 * @brief Associe un identifiant local du fichier à l'entité neuve qui le remplace.
					 * @param local Identifiant local (1..N).
					 * @param newId Entité neuve du monde qui charge.
					 * @return false, et rien n'est posé, si `local` est 0, au-delà du fichier ou déjà pris.
					 */
					bool Assign(nk_uint64 local, NkEntityId newId) noexcept {
						if (local == 0u || local > static_cast<nk_uint64>(mNewIds.Size()) ||
							mNewIds[static_cast<nk_size>(local - 1u)].IsValid()) {
							return false;
						}
						mNewIds[static_cast<nk_size>(local - 1u)] = newId;
						return true;
					}

					/**
					 * @fn Lookup
					 * @brief L'entité neuve d'un identifiant local.
					 * @param local Identifiant local (1..N).
					 * @return L'entité, ou NkEntityId::Invalid() si `local` est 0, hors du fichier ou pas encore
					 * associé.
					 */
					[[nodiscard]] NkEntityId Lookup(nk_uint64 local) const noexcept {
						if (local == 0u || local > static_cast<nk_uint64>(mNewIds.Size())) {
							return NkEntityId::Invalid();
						}
						return mNewIds[static_cast<nk_size>(local - 1u)];
					}

				private:
					::nkentseu::NkVector<NkEntityId> mNewIds;
			};

			namespace detail {

				/// @brief Profondeur maximale de descente dans les sous-structures à la recherche de références
				///        d'entités.
				constexpr uint32 kRefsMaxDepth = 8u;

				/// @brief Le type réfléchi de NkEntityId, auquel le type d'un champ se compare.
				/// @return La référence du type, valable tout le programme.
				NKECS_INLINE const ::nkentseu::reflection::NkType &EntityIdType() noexcept {
					return ::nkentseu::reflection::NkTypeOf<NkEntityId>();
				}

				/// @brief K si `t` est NkEntityId[K] (1 <= K <= 64), sinon 0.
				template <uint32 K>
				NKECS_INLINE uint32 EntityArrayLength(const ::nkentseu::reflection::NkType &t) noexcept {
					if (t.GetSize() == sizeof(NkEntityId[K]) &&
						t == ::nkentseu::reflection::NkTypeOf<NkEntityId[K]>()) {
						return K;
					}
					if constexpr (K > 1u) {
						return EntityArrayLength<K - 1u>(t);
					} else {
						return 0u;
					}
				}

				/// @brief Longueur d'un tableau C de NkEntityId décrit par un type réfléchi.
				/// @param t Type du champ.
				/// @return Le nombre d'éléments (1 à 64) si t est un tableau de NkEntityId ; 0 sinon.
				NKECS_INLINE uint32 EntityArrayLength(const ::nkentseu::reflection::NkType &t) noexcept {
					if (t.GetCategory() != ::nkentseu::reflection::NkTypeCategory::NK_TypeCategory_Array ||
						t.GetSize() % sizeof(NkEntityId) != 0u) {
						return 0u;
					}
					return EntityArrayLength<64u>(t);
				}

				/// @brief Le sous-type réfléchi d'une propriété (nullptr : pas une structure à descendre).
				NKECS_INLINE const ::nkentseu::reflection::NkClass *
				NestedType(const ::nkentseu::reflection::NkType &t) noexcept {
					return t.GetCategory() == ::nkentseu::reflection::NkTypeCategory::NK_TypeCategory_Class
							   ? t.GetClass()
							   : nullptr;
				}

				/// @brief Vrai si la classe (ses bases et ses sous-structures comprises) a au moins une référence
				///        d'entité.
				NKECS_INLINE bool ContainsRefs(const ::nkentseu::reflection::NkClass *cls, uint32 depth) noexcept {
					if (cls == nullptr || depth > kRefsMaxDepth) {
						return false;
					}
					for (const ::nkentseu::reflection::NkClass *c = cls; c != nullptr; c = c->GetBaseClass()) {
						for (nk_usize i = 0; i < c->GetPropertyCount(); ++i) {
							const ::nkentseu::reflection::NkProperty *p = c->GetPropertyAt(i);
							if (p == nullptr || p->IsTransient() || p->IsStatic() || p->IsContainer()) {
								continue;
							}
							const ::nkentseu::reflection::NkType &t = p->GetType();
							if (t == EntityIdType() || EntityArrayLength(t) > 0u ||
								ContainsRefs(NestedType(t), depth + 1u)) {
								return true;
							}
						}
					}
					return false;
				}

				/// @brief Traduit une entité en identifiant LOCAL au fichier et tient les comptes.
				/// @param e Entité référencée par un champ.
				/// @param table Table d'écriture ; nullptr : tout vaut 0.
				/// @param s Comptes mis à jour (nulles, hors du fichier, liées).
				/// @return L'identifiant local, ou 0 si l'entité est invalide ou n'est pas dans le fichier.
				NKECS_INLINE uint32 LocalRef(NkEntityId e, const NkEntityRefWriter *table,
											 NkEntityRefStats &s) noexcept {
					const uint32 local = table != nullptr ? table->Local(e) : 0u;
					if (!e.IsValid()) {
						++s.nulls;
					} else if (local == 0u) {
						++s.outsideFile;
					} else {
						++s.linked;
					}
					return local;
				}

				/// @brief Traduit un identifiant local lu dans le fichier en entité du monde et tient les comptes.
				/// @param local Identifiant local ; 0 : référence nulle.
				/// @param table Table de lecture ; nullptr : rien n'est retrouvé.
				/// @param s Comptes mis à jour (nulles, hors du fichier, liées).
				/// @return L'entité recréée, ou l'entité invalide si la référence est nulle ou introuvable.
				NKECS_INLINE NkEntityId NewRef(nk_uint64 local, const NkEntityRefReader *table,
											   NkEntityRefStats &s) noexcept {
					if (local == 0u) {
						++s.nulls;
						return NkEntityId::Invalid();
					}
					const NkEntityId e = table != nullptr ? table->Lookup(local) : NkEntityId::Invalid();
					if (e.IsValid()) {
						++s.linked;
					} else {
						++s.outsideFile;
					}
					return e;
				}

				/// @brief Lit une valeur d'archive comme un entier non signé.
				/// @param v Valeur lue.
				/// @return L'entier ; un entier signé négatif ou nul rend 0.
				NKECS_INLINE nk_uint64 IntegerOf(const ::nkentseu::NkArchiveValue &v) noexcept {
					if (v.IsUInt()) {
						return v.raw.u;
					}
					if (v.IsInt()) {
						return v.raw.i > 0 ? static_cast<nk_uint64>(v.raw.i) : 0u;
					}
					if (v.IsFloat()) {
						return v.raw.f > 0.0 ? static_cast<nk_uint64>(v.raw.f) : 0u;
					}
					return 0u;
				}

				/// @brief Pose dans `ar` (l'archive du composant, écrite par son hook) les références de `cls`, rendues
				/// LOCALES par `table`. Rend le nombre de champs de référence écrits (0 : `ar` n'est pas touchée).
				NKECS_INLINE uint32 WriteRefs(const ::nkentseu::reflection::NkClass *cls, const void *inst,
											  ::nkentseu::NkArchive &ar, const NkEntityRefWriter *table,
											  NkEntityRefStats &s, uint32 depth) noexcept {
					if (cls == nullptr || inst == nullptr || depth > kRefsMaxDepth) {
						return 0u;
					}
					uint32 written = 0u;
					for (const ::nkentseu::reflection::NkClass *c = cls; c != nullptr; c = c->GetBaseClass()) {
						for (nk_usize i = 0; i < c->GetPropertyCount(); ++i) {
							const ::nkentseu::reflection::NkProperty *p = c->GetPropertyAt(i);
							if (p == nullptr || p->IsTransient() || p->IsStatic() || p->IsContainer()) {
								continue;
							}
							const ::nkentseu::reflection::NkType &t = p->GetType();
							const uint8 *field = static_cast<const uint8 *>(inst) + p->GetOffset();
							if (t == EntityIdType()) {
								::nkentseu::NkArchive ref;
								ref.SetUInt32(::nkentseu::NkStringView("ref"),
											  LocalRef(*reinterpret_cast<const NkEntityId *>(field), table, s));
								ar.SetObject(p->GetName(), ref);
								++written;
								continue;
							}
							const uint32 k = EntityArrayLength(t);
							if (k > 0u) {
								const NkEntityId *ids = reinterpret_cast<const NkEntityId *>(field);
								::nkentseu::NkVector<::nkentseu::NkArchiveValue> locals;
								locals.Reserve(k);
								for (uint32 j = 0; j < k; ++j) {
									locals.PushBack(::nkentseu::NkArchiveValue::FromUInt32(LocalRef(ids[j], table, s)));
								}
								::nkentseu::NkArchive ref;
								ref.SetArray(::nkentseu::NkStringView("refs"), locals);
								ar.SetObject(p->GetName(), ref);
								++written;
								continue;
							}
							const ::nkentseu::reflection::NkClass *nested = NestedType(t);
							if (nested != nullptr && ContainsRefs(nested, depth + 1u)) {
								::nkentseu::NkArchive subArchive;
								if (ar.GetObject(p->GetName(), subArchive) &&
									WriteRefs(nested, field, subArchive, table, s, depth + 1u) > 0u) {
									ar.SetObject(p->GetName(), subArchive);
									++written;
								}
							}
						}
					}
					return written;
				}

				/// @brief Le symétrique : chaque champ de référence de `inst` reçoit l'entité NEUVE de son identifiant
				///        local.
				/// Une clé absente laisse le champ à sa valeur (le défaut du composant neuf : nul).
				NKECS_INLINE uint32 ReadRefs(const ::nkentseu::reflection::NkClass *cls, void *inst,
											 const ::nkentseu::NkArchive &ar, const NkEntityRefReader *table,
											 NkEntityRefStats &s, uint32 depth) noexcept {
					if (cls == nullptr || inst == nullptr || depth > kRefsMaxDepth) {
						return 0u;
					}
					uint32 readItems = 0u;
					for (const ::nkentseu::reflection::NkClass *c = cls; c != nullptr; c = c->GetBaseClass()) {
						for (nk_usize i = 0; i < c->GetPropertyCount(); ++i) {
							const ::nkentseu::reflection::NkProperty *p = c->GetPropertyAt(i);
							if (p == nullptr || p->IsTransient() || p->IsStatic() || p->IsReadOnly() ||
								p->IsContainer()) {
								continue;
							}
							const ::nkentseu::reflection::NkType &t = p->GetType();
							uint8 *field = static_cast<uint8 *>(inst) + p->GetOffset();
							const uint32 k = t == EntityIdType() ? 0u : EntityArrayLength(t);
							if (t == EntityIdType() || k > 0u) {
								if (!ar.Has(p->GetName())) {
									continue; // absente : le défaut reste
								}
								NkEntityId *ids = reinterpret_cast<NkEntityId *>(field);
								const uint32 n = k > 0u ? k : 1u;
								::nkentseu::NkArchive ref;
								::nkentseu::NkVector<::nkentseu::NkArchiveValue> locals;
								nk_uint64 single = 0u;
								const bool readable = ar.GetObject(p->GetName(), ref) &&
													  (k > 0u ? ref.GetArray(::nkentseu::NkStringView("refs"), locals)
															  : ref.GetUInt64(::nkentseu::NkStringView("ref"), single));
								if (!readable) {
									// (index, gen) bruts ou illisible : JAMAIS un index d'un autre monde.
									for (uint32 j = 0; j < n; ++j) {
										ids[j] = NkEntityId::Invalid();
									}
									++s.outsideFile;
									++readItems;
									continue;
								}
								for (uint32 j = 0; j < n; ++j) {
									const nk_uint64 local =
										k > 0u ? (j < locals.Size() ? IntegerOf(locals[j]) : 0u) : single;
									ids[j] = NewRef(local, table, s);
								}
								++readItems;
								continue;
							}
							const ::nkentseu::reflection::NkClass *nested = NestedType(t);
							if (nested != nullptr && ContainsRefs(nested, depth + 1u)) {
								::nkentseu::NkArchive subArchive;
								if (ar.GetObject(p->GetName(), subArchive)) {
									readItems += ReadRefs(nested, field, subArchive, table, s, depth + 1u);
								}
							}
						}
					}
					return readItems;
				}

			} // namespace detail

			/**
			 * @fn ForEachEntityRef
			 * @brief Appelle une fonction sur chaque référence d'entité d'une instance réfléchie : champs NkEntityId,
			 *        tableaux NkEntityId[K] et sous-structures réfléchies.
			 * @param cls   Classe de réflexion de l'instance (rien n'est fait si nulle).
			 * @param inst  Adresse de l'instance (rien n'est fait si nulle).
			 * @param fn    Fonction appelée avec chaque NkEntityId &, qu'elle peut réécrire.
			 * @param depth Profondeur de descente courante ; au-delà de 8, rien n'est vu.
			 * @return Le nombre de références vues.
			 * @note Le tampon de commandes entre fils (NkCommandBuffer.h) s'en sert pour recoudre les entités
			 *       provisoires. Les propriétés statiques et les conteneurs sont sautés.
			 */
			template <typename Fn>
			uint32 ForEachEntityRef(const ::nkentseu::reflection::NkClass *cls, void *inst, Fn &&fn,
									uint32 depth = 0u) noexcept {
				if (cls == nullptr || inst == nullptr || depth > detail::kRefsMaxDepth) {
					return 0u;
				}
				uint32 seen = 0u;
				for (const ::nkentseu::reflection::NkClass *c = cls; c != nullptr; c = c->GetBaseClass()) {
					for (nk_usize i = 0; i < c->GetPropertyCount(); ++i) {
						const ::nkentseu::reflection::NkProperty *p = c->GetPropertyAt(i);
						if (p == nullptr || p->IsStatic() || p->IsContainer()) {
							continue;
						}
						const ::nkentseu::reflection::NkType &t = p->GetType();
						uint8 *field = static_cast<uint8 *>(inst) + p->GetOffset();
						const uint32 k = t == detail::EntityIdType() ? 1u : detail::EntityArrayLength(t);
						if (k > 0u) {
							NkEntityId *ids = reinterpret_cast<NkEntityId *>(field);
							for (uint32 j = 0; j < k; ++j) {
								fn(ids[j]);
							}
							seen += k;
							continue;
						}
						seen += ForEachEntityRef(detail::NestedType(t), field, fn, depth + 1u);
					}
				}
				return seen;
			}

			/**
			 * @fn SerializeEntityRefs
			 * @brief Sérialise une entité (SerializeEntity), puis réécrit ses références d'entités en identifiants
			 *        locaux du fichier.
			 * @param world Monde de l'entité.
			 * @param id    Entité à écrire.
			 * @param ar    Archive de l'entité, complétée.
			 * @param table Table des identifiants locaux ; nullptr : toutes les références sont écrites nulles et
			 *              comptées hors du fichier.
			 * @param s     Compte des références, augmenté.
			 * @return false si l'entité n'est pas vivante, true sinon.
			 */
			NKECS_INLINE nk_bool SerializeEntityRefs(NkWorld &world, NkEntityId id, ::nkentseu::NkArchive &ar,
													 const NkEntityRefWriter *table, NkEntityRefStats &s) noexcept {
				if (!SerializeEntity(world, id, ar)) {
					return false;
				}
				const NkEntityRecord *rec = world.EntityIndex().GetRecord(id);
				if (!rec || rec->archetypeId == kInvalidArchetypeId) {
					return true;
				}
				NkArchetype *arch = world.Graph().Get(rec->archetypeId);
				if (!arch) {
					return true;
				}
				const uint32 row = rec->row;
				arch->Mask().ForEach([&](NkComponentId cid) {
					const ComponentMeta *meta = NkTypeRegistry::Global().Get(cid);
					if (!meta || !meta->serialize || !meta->name || !detail::ContainsRefs(meta->reflectClass, 0u)) {
						return;
					}
					NkComponentPool *pool = arch->GetPool(cid);
					const void *comp = pool ? pool->At(row) : nullptr;
					::nkentseu::NkArchive sub;
					if (!comp || !ar.GetObject(::nkentseu::NkStringView(meta->name), sub)) {
						return;
					}
					if (detail::WriteRefs(meta->reflectClass, comp, sub, table, s, 0u) > 0u) {
						ar.SetObject(::nkentseu::NkStringView(meta->name), sub);
					}
				});
				return true;
			}

			/**
			 * @fn DeserializeEntityRefs
			 * @brief Recoud les références d'entités d'une entité déjà relue (DeserializeEntity) par la table.
			 * @param world Monde qui charge.
			 * @param id    Entité neuve, déjà pourvue de ses composants.
			 * @param ar    Archive de cette entité.
			 * @param table Table « identifiant local -> entité neuve ».
			 * @param s     Compte des références, augmenté.
			 * @return false si l'entité n'existe pas dans le monde, true sinon.
			 */
			NKECS_INLINE nk_bool DeserializeEntityRefs(NkWorld &world, NkEntityId id, const ::nkentseu::NkArchive &ar,
													   const NkEntityRefReader *table, NkEntityRefStats &s) noexcept {
				if (!world.EntityIndex().GetRecord(id)) {
					return false;
				}
				const ::nkentseu::NkVector<::nkentseu::NkArchiveEntry> &entries = ar.Entries();
				for (nk_size i = 0; i < entries.Size(); ++i) {
					const ::nkentseu::NkArchiveEntry &e = entries[i];
					if (!e.node.IsObject()) {
						continue;
					}
					const NkComponentId cid = FindComponentIdByName(e.key.CStr());
					const ComponentMeta *meta =
						cid != kInvalidComponentId ? NkTypeRegistry::Global().Get(cid) : nullptr;
					if (!meta || !meta->deserialize || !detail::ContainsRefs(meta->reflectClass, 0u)) {
						continue;
					}
					void *comp = GetComponentRaw(world, id, cid);
					::nkentseu::NkArchive sub;
					if (comp && ar.GetObject(e.key.View(), sub)) {
						detail::ReadRefs(meta->reflectClass, comp, sub, table, s, 0u);
					}
				}
				return true;
			}

			// =====================================================================
			// 3. SERIALISATION D'ENTITÉS ET DU MONDE
			// =====================================================================
			// Clé "entities" -> tableau d'objets, chaque objet = { "id": <local>, <composant>: {...}, ... }.
			// (27/11/2026) « id » est l'identifiant LOCAL (1..N, le rang dans le fichier), celui des
			// {"ref": ...} ; avant, c'était le Pack() brut, « purement informatif ».

			/**
			 * @fn SerializeEntities
			 * @brief Sérialise les entités `ids` (vivantes, sans doublon, dans cet ordre) sous "entities". Une
			 *        référence vers une entité hors de la liste est écrite NULLE, avec un avertissement.
			 * @param world Monde des entités.
			 * @param ids   Tableau des entités ; les mortes et les doublons sont sautés.
			 * @param n     Nombre d'éléments de `ids`.
			 * @param ar    Archive qui reçoit la clé "entities".
			 * @param stats Si non nul, reçoit le compte des références.
			 * @return true (une liste vide produit un tableau vide).
			 */
			NKECS_INLINE nk_bool SerializeEntities(NkWorld &world, const NkEntityId *ids, nk_size n,
												   ::nkentseu::NkArchive &ar,
												   NkEntityRefStats *stats = nullptr) noexcept {
				NkEntityRefWriter table;
				::nkentseu::NkVector<NkEntityId> order;
				for (nk_size i = 0; ids != nullptr && i < n; ++i) {
					if (world.IsAlive(ids[i]) && table.Local(ids[i]) == 0u) {
						table.Add(ids[i]);
						order.PushBack(ids[i]);
					}
				}
				NkEntityRefStats s;
				::nkentseu::NkVector<::nkentseu::NkArchive> entityArchives;
				entityArchives.Reserve(order.Size());
				for (nk_size i = 0; i < order.Size(); ++i) {
					::nkentseu::NkArchive entAr;
					entAr.SetUInt32(::nkentseu::NkStringView("id"), table.Local(order[i]));
					SerializeEntityRefs(world, order[i], entAr, &table, s);
					entityArchives.PushBack(entAr);
				}
				ar.SetObjectArray(::nkentseu::NkStringView("entities"), entityArchives);
				if (s.outsideFile > 0u) {
					logger.Warn("[NKECS] {0} reference(s) d'entite hors du fichier : ecrites nulles", s.outsideFile);
				}
				if (stats) {
					*stats = s;
				}
				return true;
			}

			/**
			 * @fn SerializeWorld
			 * @brief Sérialise toutes les entités vivantes du monde sous la clé
			 *        "entities" (tableau d'objets entité).
			 * @param world Monde à écrire.
			 * @param ar    Archive qui reçoit la clé "entities".
			 * @param stats Si non nul, reçoit le compte des références.
			 * @return true (toujours : un monde vide produit un tableau vide).
			 */
			NKECS_INLINE nk_bool SerializeWorld(NkWorld &world, ::nkentseu::NkArchive &ar,
												NkEntityRefStats *stats = nullptr) noexcept {
				::nkentseu::NkVector<NkEntityId> ids;
				NkArchetypeGraph &graph = world.Graph();
				const uint32 archCount = graph.Count();
				for (uint32 a = 0; a < archCount; ++a) {
					NkArchetype *arch = graph.Get(a);
					if (!arch || arch->Empty()) {
						continue;
					}
					arch->ForEachRow([&](uint32 /*row*/, NkEntityId eid) {
						// Relever l'identifiant de chaque ligne.
						ids.PushBack(eid);
					});
				}
				return SerializeEntities(world, ids.Data(), ids.Size(), ar, stats);
			}

			// =====================================================================
			// 4. DESERIALISATION (recrée les entités, puis recoud leurs références)
			// =====================================================================
			/**
			 * @fn DeserializeEntities
			 * @brief Recrée les entités de la clé "entities" dans de NOUVELLES entités (passe 1 : composants), puis
			 *        recoud chaque référence d'entité par la table « id local -> entité neuve » (passe 2 : toutes les
			 *        entités existent). Hors du fichier, brute ou illisible : nulle, avec un avertissement.
			 * @param world Monde qui charge.
			 * @param ar    Archive qui porte la clé "entities".
			 * @param out   Si non nul : les entités neuves, dans l'ordre du fichier (ajoutées à la fin).
			 * @param stats Si non nul, reçoit le compte des références.
			 * @return true (un tableau absent/vide laisse le monde inchangé).
			 */
			NKECS_INLINE nk_bool DeserializeEntities(NkWorld &world, const ::nkentseu::NkArchive &ar,
													 ::nkentseu::NkVector<NkEntityId> *out = nullptr,
													 NkEntityRefStats *stats = nullptr) noexcept {
				::nkentseu::NkVector<::nkentseu::NkArchive> entityArchives;
				if (!ar.GetObjectArray(::nkentseu::NkStringView("entities"), entityArchives)) {
					return true; // pas d'entités : rien à faire
				}
				const nk_size n = entityArchives.Size();
				NkEntityRefReader table;
				table.Reserve(n);
				::nkentseu::NkVector<NkEntityId> newIds;
				newIds.Reserve(n);
				uint32 withoutId = 0u;
				for (nk_size i = 0; i < n; ++i) {
					const NkEntityId eid = world.CreateEntity();
					DeserializeEntity(world, eid, entityArchives[i]);
					nk_uint64 local = 0u;
					if (!entityArchives[i].GetUInt64(::nkentseu::NkStringView("id"), local) ||
						!table.Assign(local, eid)) {
						++withoutId; // un ancien fichier (Pack() brut) ou abîmé : personne ne la désigne
					}
					newIds.PushBack(eid);
				}
				NkEntityRefStats s;
				for (nk_size i = 0; i < n; ++i) {
					DeserializeEntityRefs(world, newIds[i], entityArchives[i], &table, s);
				}
				if (s.outsideFile > 0u) {
					logger.Warn("[NKECS] {0} reference(s) d'entite hors du fichier : relues nulles", s.outsideFile);
				}
				if (withoutId > 0u && s.linked + s.outsideFile > 0u) {
					logger.Warn("[NKECS] {0} entite(s) sans identifiant local lisible", withoutId);
				}
				if (out) {
					for (nk_size i = 0; i < n; ++i) {
						out->PushBack(newIds[i]);
					}
				}
				if (stats) {
					*stats = s;
				}
				return true;
			}

			/**
			 * @fn DeserializeWorld
			 * @brief Recrée dans le monde les entités d'une archive écrite par SerializeWorld
			 *        (DeserializeEntities sans liste de sortie).
			 * @param world Monde qui charge ; ses entités existantes restent.
			 * @param ar    Archive qui porte la clé "entities".
			 * @param stats Si non nul, reçoit le compte des références.
			 * @return true (un tableau absent/vide laisse le monde inchangé).
			 */
			NKECS_INLINE nk_bool DeserializeWorld(NkWorld &world, const ::nkentseu::NkArchive &ar,
												  NkEntityRefStats *stats = nullptr) noexcept {
				return DeserializeEntities(world, ar, nullptr, stats);
			}

		} // namespace serialization
	} // namespace ecs
} // namespace nkentseu

#endif // NKECS_SERIALIZATION_NKENTITYSERIALIZATION_H
