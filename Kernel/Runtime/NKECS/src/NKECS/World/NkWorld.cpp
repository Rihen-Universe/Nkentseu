// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// World/NkWorld.cpp — Implémentation des méthodes non-inline de NkWorld
// =============================================================================
#include "NKECS/World/NkWorld.h"
#include "NKECS/World/NkCommandBuffer.h" // (27/11/2026, ecs-std-6) le tampon entre fils
#include "NKECS/Storage/NkArchetypeGraph.h"
#include "NKMemory/NkUtils.h" // NkMemCopy (accès sans gabarit, 25/11/2026)

namespace nkentseu {
	namespace ecs {

		namespace {
			// (25/11/2026, scripts) Remplace le contenu d'un composant déjà construit par les
			// octets de `valeur` : par ses crochets s'il en a (type C++), sinon par copie
			// d'octets (composant dynamique, trivial).
			void EcrireComposant(const ComponentMeta &meta, void *dst, const void *valeur) noexcept {
				if (meta.isZeroSize || dst == nullptr || valeur == nullptr || dst == valeur) {
					return;
				}
				if (meta.copyConstruct != nullptr) {
					if (meta.destruct != nullptr) {
						meta.destruct(dst, 1u);
					}
					meta.copyConstruct(dst, valeur, 1u);
				} else {
					::nkentseu::memory::NkMemCopy(dst, valeur, meta.size);
				}
			}

			void *AdresseDans(NkArchetype *arch, const ComponentMeta &meta, uint32 row) noexcept {
				if (arch == nullptr || meta.isZeroSize) {
					return nullptr;
				}
				NkComponentPool *pool = arch->GetPool(meta.id);
				return pool != nullptr ? pool->At(row) : nullptr;
			}
		} // namespace

		NkWorld::NkWorld() noexcept {
			// Le graphe d'archétypes et l'index d'entités s'initialisent
			// automatiquement via leurs constructeurs par défaut.
			// (27/11/2026, ecs-std-6) Le tampon entre fils, créé ICI (pas à la première demande : deux fils la
			// feraient en même temps).
			mParallel = new NkParallelCommandBuffer();
		}

		NkWorld::~NkWorld() noexcept {
			delete mParallel;
			mParallel = nullptr;
		}

		void NkWorld::Destroy(NkEntityId id) noexcept {
			if (!mEntityIndex.IsAlive(id)) {
				return;
			}

			NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			if (rec && rec->archetypeId != kInvalidArchetypeId) {
				NkArchetype *arch = mGraph.Get(rec->archetypeId);
				if (arch) {
					// Swap-remove : l'entité en dernière position est déplacée
					const NkEntityId swapped = arch->RemoveEntity(rec->row);
					if (swapped.IsValid()) {
						// Mettre à jour l'index de l'entité déplacée
						mEntityIndex.SetRecord(swapped, rec->archetypeId, rec->row);
					}
				}
			}

			// Libère l'identifiant (incrémente la génération)
			mEntityIndex.Free(id);
		}

		void NkWorld::DestroyDeferred(NkEntityId id) noexcept {
			mDeferredOps.PushBack(
				{DeferredOp::Kind::Destroy, id, kInvalidComponentId,
				 NkFunction<void(NkWorld &, NkEntityId)>([](NkWorld &w, NkEntityId eid) { w.Destroy(eid); })});
		}

		void NkWorld::Defer(NkFunction<void(NkWorld &)> commande) noexcept {
			if (!commande) {
				return;
			}
			mDeferredOps.PushBack({DeferredOp::Kind::Call, NkEntityId::Invalid(), kInvalidComponentId,
								   NkFunction<void(NkWorld &, NkEntityId)>(
									   [c = traits::NkMove(commande)](NkWorld &w, NkEntityId) mutable { c(w); })});
		}

		void NkWorld::FlushDeferred() noexcept {
			// Exécute les opérations dans l'ordre de soumission.
			// (27/11/2026, ecs-std-5) PAR LOTS : une commande peut en différer d'autres (Defer qui ajoute des
			// composants par AddDeferred) ; elles forment le lot suivant, joué dans ce même Flush, après elle. Avant,
			// l'opération en cours était lue PAR RÉFÉRENCE dans le tableau qu'elle agrandissait : un PushBack qui
			// le déplaçait détruisait la fonction pendant son propre appel. Au plus kMaxLots lots : une commande qui se
			// redifférerait sans fin attend le Flush suivant au lieu de bloquer l'image.
			constexpr uint32 kMaxLots = 64u;
			// (27/11/2026, ecs-std-6) D'abord le tampon entre fils (les systèmes parallèles de l'image), fusionné
			// dans l'ordre (clé, rang d'écriture) : le même monde, quel que soit l'ordre des fils.
			if (mParallel != nullptr) {
				(void)mParallel->Playback(*this);
			}
			for (uint32 lot = 0; lot < kMaxLots && !mDeferredOps.Empty(); ++lot) {
				NkVector<DeferredOp> enCours;
				enCours.Swap(mDeferredOps);
				for (nk_usize i = 0; i < enCours.Size(); ++i) {
					DeferredOp &op = enCours[i];
					if (op.fn) {
						op.fn(*this, op.entity);
					}
				}
			}
		}

		void NkWorld::RemoveImpl(NkEntityId id, NkComponentId cid) noexcept {
			if (!mEntityIndex.IsAlive(id)) {
				return;
			}

			NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			if (!rec || rec->archetypeId == kInvalidArchetypeId) {
				return; // Aucun composant → rien à faire
			}

			NkArchetype *oldArch = mGraph.Get(rec->archetypeId);
			if (!oldArch || !oldArch->Has(cid)) {
				return; // Le composant n'existe pas sur cette entité
			}

			// Calcule l'archétype cible (sans ce composant)
			const NkArchetypeId oldArchId = rec->archetypeId;
			const uint32 oldRow = rec->row;
			const NkArchetypeId newArchId = mGraph.RemoveComponent(oldArchId, cid);

			if (newArchId == kInvalidArchetypeId) {
				// Plus aucun composant → l'entité retourne à l'état "vide"
				const NkEntityId swapped = oldArch->RemoveEntity(oldRow);
				if (swapped.IsValid()) {
					mEntityIndex.SetRecord(swapped, oldArchId, oldRow);
				}
				mEntityIndex.SetRecord(id, kInvalidArchetypeId, 0xFFFFFFFFu);
				return;
			}

			NkArchetype *newArch = mGraph.Get(newArchId);
			NKECS_ASSERT(newArch);

			// Migration : copie les composants restants dans le nouvel archétype
			const uint32 newRow = newArch->MigrateFrom(*oldArch, oldRow, id);

			// Suppression dans l'ancien archétype
			const NkEntityId swapped = oldArch->RemoveEntity(oldRow);
			if (swapped.IsValid()) {
				mEntityIndex.SetRecord(swapped, oldArchId, oldRow);
			}

			// Mise à jour de l'index
			mEntityIndex.SetRecord(id, newArchId, newRow);
		}

		// =====================================================================
		// (25/11/2026, scripts) Accès SANS GABARIT (déclarations : NkWorld.h)
		// =====================================================================

		void *NkWorld::AddRaw(NkEntityId id, NkComponentId cid, const void *valeur) noexcept {
			const ComponentMeta *meta = NkTypeRegistry::Global().Get(cid);
			if (meta == nullptr || meta->id != cid || !mEntityIndex.IsAlive(id)) {
				return nullptr;
			}
			NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			if (rec == nullptr) {
				return nullptr;
			}

			// Déjà présent : on remplace la valeur (même règle que AddImpl, CAS 1).
			if (rec->archetypeId != kInvalidArchetypeId) {
				NkArchetype *arch = mGraph.Get(rec->archetypeId);
				if (arch != nullptr && arch->Has(cid)) {
					void *p = AdresseDans(arch, *meta, rec->row);
					EcrireComposant(*meta, p, valeur);
					return p;
				}
			}

			// Nouveau : migration d'archétype (même chemin que AddImpl, CAS 2).
			const NkArchetypeId oldArchId = rec->archetypeId;
			const uint32 oldRow = rec->row;
			const NkArchetypeId newArchId = (oldArchId == kInvalidArchetypeId) ? mGraph.GetOrCreate(SingleMask(cid))
																			   : mGraph.AddComponent(oldArchId, cid);
			NkArchetype *newArch = mGraph.Get(newArchId);
			if (newArch == nullptr) {
				return nullptr;
			}
			uint32 newRow = 0;
			if (oldArchId != kInvalidArchetypeId) {
				NkArchetype *oldArch = mGraph.Get(oldArchId);
				newRow = newArch->MigrateFrom(*oldArch, oldRow, id);
				const NkEntityId swapped = oldArch->RemoveEntity(oldRow);
				if (swapped.IsValid()) {
					mEntityIndex.SetRecord(swapped, oldArchId, oldRow);
				}
			} else {
				newRow = newArch->AddEntity(id);
			}
			mEntityIndex.SetRecord(id, newArchId, newRow);

			void *p = AdresseDans(newArch, *meta, newRow);
			EcrireComposant(*meta, p, valeur);
			return p;
		}

		void *NkWorld::GetRaw(NkEntityId id, NkComponentId cid) noexcept {
			const ComponentMeta *meta = NkTypeRegistry::Global().Get(cid);
			const NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			if (meta == nullptr || meta->id != cid || rec == nullptr || rec->archetypeId == kInvalidArchetypeId ||
				!mEntityIndex.IsAlive(id)) {
				return nullptr;
			}
			NkArchetype *arch = mGraph.Get(rec->archetypeId);
			if (arch == nullptr || !arch->Has(cid)) {
				return nullptr;
			}
			return AdresseDans(arch, *meta, rec->row);
		}

		bool NkWorld::HasRaw(NkEntityId id, NkComponentId cid) const noexcept {
			const NkEntityRecord *rec = mEntityIndex.GetRecord(id);
			if (rec == nullptr || rec->archetypeId == kInvalidArchetypeId || !mEntityIndex.IsAlive(id)) {
				return false;
			}
			const NkArchetype *arch = mGraph.Get(rec->archetypeId);
			return arch != nullptr && arch->Has(cid);
		}

		void NkWorld::RemoveRaw(NkEntityId id, NkComponentId cid) noexcept {
			RemoveImpl(id, cid);
		}

		uint32 NkWorld::ForEachRaw(const NkComponentId *ids, uint32 n, NkRawEachFn fn, void *utilisateur) noexcept {
			if (ids == nullptr || fn == nullptr || n == 0u || n > kMaxRawQuery) {
				return 0u;
			}
			const ComponentMeta *metas[kMaxRawQuery] = {};
			NkComponentMask requis;
			for (uint32 i = 0; i < n; ++i) {
				metas[i] = NkTypeRegistry::Global().Get(ids[i]);
				if (metas[i] == nullptr || metas[i]->id != ids[i]) {
					return 0u;
				}
				requis.Set(ids[i]);
			}
			NkComponentMask aucun{};
			uint32 visites = 0u;
			mGraph.ForEachMatching(requis, aucun, [&](NkArchetype *arch) {
				void *comps[kMaxRawQuery] = {};
				const uint32 lignes = arch->Count();
				for (uint32 row = 0; row < lignes; ++row) {
					for (uint32 i = 0; i < n; ++i) {
						comps[i] = AdresseDans(arch, *metas[i], row);
					}
					fn(utilisateur, arch->GetEntity(row), comps);
					++visites;
				}
			});
			return visites;
		}

	} // namespace ecs
} // namespace nkentseu
