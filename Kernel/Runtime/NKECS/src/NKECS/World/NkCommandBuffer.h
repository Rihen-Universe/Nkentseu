// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKECS/World/NkCommandBuffer.h (27/11/2026, ecs-std-6) : le tampon de commandes PROTÉGÉ ENTRE FILS.
//
// Des systèmes PARALLÈLES (NkSystemDesc::runInParallel, le défaut) créent, détruisent, ajoutent ou retirent des
// composants : ils ne peuvent pas toucher le monde pendant la vague (les archétypes bougeraient sous les autres
// fils). Comme l'EntityCommandBuffer.ParallelWriter d'Unity, chaque commande porte une CLÉ DE TRI (la clé du
// travail qui l'écrit : l'index de l'entité traitée, d'un lot) ; chaque fil écrit dans SON tampon (aucun verrou
// à l'écriture, sauf la première fois par fil et par époque) ; Playback, sur le fil principal, fusionne les
// tampons dans l'ordre (clé, rang d'écriture) : le résultat ne dépend pas du fil qui a écrit, ni de l'ordre
// dans lequel les fils ont tourné. Il est celui de l'exécution EN SÉRIE des travaux par clé croissante.
// CONTRAT (celui d'Unity) : une clé appartient à UN travail à la fois (deux fils qui écrivent la même clé
// donnent un ordre qui dépend des fils) ; Playback ne tourne pas pendant qu'un fil écrit.
// CreateEntity rend une entité PROVISOIRE (génération 0xFFFFFFFF) : les commandes suivantes du même tampon la
// désignent ; Playback crée la vraie entité dans l'ordre fusionné (des index DÉTERMINISTES) et la recoud dans les
// commandes, ET dans les champs NkEntityId des composants ajoutés (par la réflexion, ForEachEntityRef).
// NkWorld en possède un (ParallelCommands()), joué au début de FlushDeferred.
// Banc : Engine/Noge/tests/test_tampon_commandes.cpp (tc3, tc4).
// =============================================================================
#pragma once

#include "NKECS/NkECSDefines.h"
#include "NKECS/Core/NkTypeRegistry.h"
#include "NKECS/World/NkWorld.h"
#include "NKECS/Serialization/NkEntitySerialization.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Utilities/NkSort.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKPlatform/NkCompilerDetect.h"
#include "NKThreading/NkMutex.h"

namespace nkentseu {
	namespace ecs {

		class NkParallelCommandBuffer {
			public:
				static constexpr uint32 kMaxFils = 64u;					// au-delà : un tampon commun, sous verrou
				static constexpr uint32 kGenProvisoire = 0xFFFFFFFFu; // la génération d'une entité provisoire
				static constexpr uint32 kMaxCreesParFil = 1u << 24u;

				NkParallelCommandBuffer() noexcept : mEpoque(ProchaineEpoque()) {
				}
				NkParallelCommandBuffer(const NkParallelCommandBuffer &) = delete;
				NkParallelCommandBuffer &operator=(const NkParallelCommandBuffer &) = delete;

				[[nodiscard]] static bool EstProvisoire(NkEntityId e) noexcept {
					return e.gen == kGenProvisoire;
				}

				// ── Écriture : depuis N'IMPORTE QUEL fil ─────────────────────────────────────────────────────
				/// Une entité PROVISOIRE (Invalid si le fil a déjà créé 2^24 entités dans cette époque).
				NkEntityId CreateEntity(uint32 cle) noexcept {
					const uint32 fil = MonFil();
					Fil &f = mFils[fil];
					if (fil == kMaxFils) {
						threading::NkScopedLockMutex verrou(mMutex);
						return CreerDans(f, fil, cle);
					}
					return CreerDans(f, fil, cle);
				}

				void Destroy(uint32 cle, NkEntityId e) noexcept {
					Pousser(cle, Genre::Detruire, e, NkFunction<void(NkWorld &, NkEntityId)>());
				}

				template <typename T> void Add(uint32 cle, NkEntityId e, const T &valeur = T{}) noexcept {
					NkParallelCommandBuffer *soi = this;
					Pousser(cle, Genre::Ajouter, e, [valeur, soi](NkWorld &w, NkEntityId cible) {
						w.Add<T>(cible, valeur);
						const ComponentMeta *meta = NkTypeRegistry::Global().Get(NkIdOf<T>());
						T *c = w.Get<T>(cible);
						if (meta != nullptr && meta->reflectClass != nullptr && c != nullptr) {
							serialization::ForEachEntityRef(meta->reflectClass, c, [soi](NkEntityId &r) {
								if (EstProvisoire(r)) {
									r = soi->Resoudre(r);
								}
							});
						}
					});
				}

				template <typename T> void Remove(uint32 cle, NkEntityId e) noexcept {
					Pousser(cle, Genre::Retirer, e, [](NkWorld &w, NkEntityId cible) { w.Remove<T>(cible); });
				}

				/// Une commande libre (elle reçoit le monde ; Resoudre lui rend les vraies entités).
				void Call(uint32 cle, NkFunction<void(NkWorld &)> commande) noexcept {
					Pousser(cle, Genre::Appeler, NkEntityId::Invalid(),
							[c = traits::NkMove(commande)](NkWorld &w, NkEntityId) mutable { c(w); });
				}

				// ── Lecture : le fil principal, aucun écrivain actif ─────────────────────────────────────────
				/// La vraie entité d'une provisoire (après sa création par Playback ; Invalid avant) ; `e` sinon.
				[[nodiscard]] NkEntityId Resoudre(NkEntityId e) const noexcept {
					if (!EstProvisoire(e)) {
						return e;
					}
					const uint32 fil = e.index >> 24u;
					const uint32 k = e.index & (kMaxCreesParFil - 1u);
					if (fil > kMaxFils || k >= static_cast<uint32>(mReelles[fil].Size())) {
						return NkEntityId::Invalid();
					}
					return mReelles[fil][k];
				}

				[[nodiscard]] nk_usize Count() const noexcept {
					nk_usize n = 0;
					for (uint32 i = 0; i <= kMaxFils; ++i) {
						n += mFils[i].commandes.Size();
					}
					return n;
				}

				/// Joue toutes les commandes dans l'ordre (clé, rang d'écriture), puis vide les tampons et ouvre une
				/// nouvelle époque. Rend le nombre de commandes jouées. Une commande sur une entité morte, ou sur une
				/// provisoire pas encore créée (la clé de sa création vient APRÈS), est sautée et comptée.
				uint32 Playback(NkWorld &w) noexcept {
					NkVector<Ref> ordre;
					for (uint32 fil = 0; fil <= kMaxFils; ++fil) {
						Fil &f = mFils[fil];
						for (uint32 i = 0; i < static_cast<uint32>(f.commandes.Size()); ++i) {
							ordre.PushBack(Ref{f.commandes[i].cle, f.commandes[i].rang, fil, i});
						}
						mReelles[fil].Clear();
						mReelles[fil].Resize(f.crees, NkEntityId::Invalid());
					}
					if (!ordre.Empty()) {
						NkSort(ordre.Data(), ordre.Data() + ordre.Size(), [](const Ref &a, const Ref &b) {
							if (a.cle != b.cle) {
								return a.cle < b.cle;
							}
							if (a.rang != b.rang) {
								return a.rang < b.rang;
							}
							return a.fil < b.fil; // (seulement si le contrat est rompu : une clé sur deux fils)
						});
					}
					uint32 jouees = 0u;
					mSautees = 0u;
					for (nk_size i = 0; i < ordre.Size(); ++i) {
						Commande &c = mFils[ordre[i].fil].commandes[ordre[i].i];
						if (c.genre == Genre::Creer) {
							const NkEntityId reelle = w.CreateEntity();
							const uint32 fil = c.entite.index >> 24u;
							const uint32 k = c.entite.index & (kMaxCreesParFil - 1u);
							if (fil <= kMaxFils && k < static_cast<uint32>(mReelles[fil].Size())) {
								mReelles[fil][k] = reelle;
							}
							++jouees;
							continue;
						}
						if (c.genre == Genre::Appeler) {
							c.fn(w, NkEntityId::Invalid());
							++jouees;
							continue;
						}
						const NkEntityId e = Resoudre(c.entite);
						if (!w.IsAlive(e)) {
							++mSautees;
							continue;
						}
						if (c.genre == Genre::Detruire) {
							w.Destroy(e);
						} else {
							c.fn(w, e);
						}
						++jouees;
					}
					for (uint32 fil = 0; fil <= kMaxFils; ++fil) {
						mFils[fil].commandes.Clear();
						mFils[fil].crees = 0u;
						mFils[fil].rang = 0u;
					}
					mDerniersFils = mNbFils;
					mNbFils = 0u;
					mEpoque.Store(ProchaineEpoque());
					return jouees;
				}

				/// Les commandes sautées au dernier Playback (entité morte, ou provisoire créée trop tard).
				[[nodiscard]] uint32 Sautees() const noexcept {
					return mSautees;
				}

				/// Le nombre de fils qui avaient écrit avant le dernier Playback (le banc : la preuve du parallèle).
				[[nodiscard]] uint32 DerniersFils() const noexcept {
					return mDerniersFils;
				}

			private:
				enum class Genre : uint8 { Creer, Detruire, Ajouter, Retirer, Appeler };

				struct Commande {
						uint32 cle = 0u;
						uint32 rang = 0u; // l'ordre d'écriture dans le tampon de ce fil
						Genre genre = Genre::Appeler;
						NkEntityId entite;
						NkFunction<void(NkWorld &, NkEntityId)> fn;
				};

				struct Fil {
						NkVector<Commande> commandes;
						uint32 crees = 0u;
						uint32 rang = 0u;
				};

				struct Ref {
						uint32 cle;
						uint32 rang;
						uint32 fil;
						uint32 i;
				};

				struct Cache {
						const NkParallelCommandBuffer *tampon;
						uint32 epoque;
						uint32 fil;
				};

				// Une époque UNIQUE dans le programme : un tampon détruit puis recréé à la même adresse ne reprend pas
				// le fil d'un autre.
				static uint32 ProchaineEpoque() noexcept {
					static NkAtomic<uint32> sEpoques{1u};
					return sEpoques.FetchAdd(1u);
				}

				// Le tampon de CE fil : pris une fois par fil et par époque, sous verrou ; ensuite sans verrou.
				uint32 MonFil() noexcept {
					static NKENTSEU_THREAD_LOCAL Cache tCache = {nullptr, 0u, 0u};
					const uint32 ep = mEpoque.Load();
					if (tCache.tampon == this && tCache.epoque == ep) {
						return tCache.fil;
					}
					threading::NkScopedLockMutex verrou(mMutex);
					const uint32 fil = mNbFils < kMaxFils ? mNbFils++ : kMaxFils;
					tCache = Cache{this, ep, fil};
					return fil;
				}

				NkEntityId CreerDans(Fil &f, uint32 fil, uint32 cle) noexcept {
					if (f.crees >= kMaxCreesParFil) {
						return NkEntityId::Invalid();
					}
					NkEntityId e;
					e.index = (fil << 24u) | f.crees;
					e.gen = kGenProvisoire;
					++f.crees;
					Commande c;
					c.cle = cle;
					c.rang = f.rang++;
					c.genre = Genre::Creer;
					c.entite = e;
					f.commandes.PushBack(traits::NkMove(c));
					return e;
				}

				void Pousser(uint32 cle, Genre genre, NkEntityId e, NkFunction<void(NkWorld &, NkEntityId)> fn) noexcept {
					const uint32 fil = MonFil();
					Fil &f = mFils[fil];
					Commande c;
					c.cle = cle;
					c.genre = genre;
					c.entite = e;
					c.fn = traits::NkMove(fn);
					if (fil == kMaxFils) {
						threading::NkScopedLockMutex verrou(mMutex);
						c.rang = f.rang++;
						f.commandes.PushBack(traits::NkMove(c));
						return;
					}
					c.rang = f.rang++;
					f.commandes.PushBack(traits::NkMove(c));
				}

				Fil mFils[kMaxFils + 1u];				   // [kMaxFils] : le tampon commun
				NkVector<NkEntityId> mReelles[kMaxFils + 1u]; // les vraies entités des provisoires, par fil
				threading::NkMutex mMutex;
				uint32 mNbFils = 0u;
				NkAtomic<uint32> mEpoque;
				uint32 mSautees = 0u;
				uint32 mDerniersFils = 0u;
		};

	} // namespace ecs
} // namespace nkentseu
