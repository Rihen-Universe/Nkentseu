/**
 * @file NkCommandBuffer.h
 * @brief NKECS/World/NkCommandBuffer.h (27/11/2026) : le tampon de commandes PROTÉGÉ ENTRE FILS.
 * @details Des systèmes PARALLÈLES (NkSystemDesc::runInParallel, le défaut) créent, détruisent, ajoutent ou retirent des
 *          composants : ils ne peuvent pas toucher le monde pendant la vague (les archétypes bougeraient sous les autres
 *          fils). Comme l'EntityCommandBuffer.ParallelWriter d'Unity, chaque commande porte une CLÉ DE TRI (la clé du
 *          travail qui l'écrit : l'index de l'entité traitée, d'un lot) ; chaque fil écrit dans SON tampon (aucun verrou
 *          à l'écriture, sauf la première fois par fil et par époque) ; Playback, sur le fil principal, fusionne les
 *          tampons dans l'ordre (clé, rang d'écriture) : le résultat ne dépend pas du fil qui a écrit, ni de l'ordre
 *          dans lequel les fils ont tourné. Il est celui de l'exécution EN SÉRIE des travaux par clé croissante.
 *          CONTRAT (celui d'Unity) : une clé appartient à UN travail à la fois (deux fils qui écrivent la même clé
 *          donnent un ordre qui dépend des fils) ; Playback ne tourne pas pendant qu'un fil écrit.
 *          CreateEntity rend une entité PROVISOIRE (génération 0xFFFFFFFF) : les commandes suivantes du même tampon la
 *          désignent ; Playback crée la vraie entité dans l'ordre fusionné (des index DÉTERMINISTES) et la recoud dans les
 *          commandes, ET dans les champs NkEntityId des composants ajoutés (par la réflexion, ForEachEntityRef).
 *          NkWorld en possède un (ParallelCommands()), joué au début de FlushDeferred.
 *          Banc : Engine/Noge/tests/test_tampon_commandes.cpp (tc3, tc4).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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

		/**
		 * @class NkParallelCommandBuffer
		 * @brief Le tampon de commandes que des systèmes PARALLÈLES remplissent, joué ensuite sur le fil principal.
		 *
		 * Chaque fil écrit dans son propre tampon ; Playback fusionne dans l'ordre (clé, rang d'écriture), ce qui
		 * donne le même monde quel que soit l'ordre des fils.
		 * @note Une clé appartient à un seul travail à la fois ; Playback ne tourne pas pendant qu'un fil écrit.
		 *       Détail : le bloc en tête de ce fichier.
		 * @ingroup ECSWorld
		 */
		class NkParallelCommandBuffer {
			public:
				static constexpr uint32 kMaxThreadBuffers = 64u;	   ///< au-delà : un tampon commun, sous verrou
				static constexpr uint32 kProvisionalGen = 0xFFFFFFFFu; ///< la génération d'une entité provisoire
				/// @brief Nombre maximal d'entités provisoires créées par un fil (2 puissance 24) ; au-delà, la
				///        création rend l'entité invalide.
				static constexpr uint32 kMaxCreatedPerThread = 1u << 24u;

				/// @brief Construit un tampon vide et lui attribue une époque neuve.
				NkParallelCommandBuffer() noexcept : mEpoch(NextEpoch()) {
				}

				/// @brief Copie interdite : les tampons des fils n'appartiennent qu'à ce tampon.
				NkParallelCommandBuffer(const NkParallelCommandBuffer &) = delete;
				/// @brief Affectation par copie interdite, pour la même raison.
				NkParallelCommandBuffer &operator=(const NkParallelCommandBuffer &) = delete;

				/**
				 * @fn IsProvisional
				 * @brief Vrai si `e` est une entité provisoire rendue par CreateEntity.
				 * @param e Identifiant testé.
				 * @return true si sa génération vaut kProvisionalGen.
				 */
				[[nodiscard]] static bool IsProvisional(NkEntityId e) noexcept {
					return e.gen == kProvisionalGen;
				}

				// ── Écriture : depuis N'IMPORTE QUEL fil ─────────────────────────────────────────────────────
				/**
				 * @fn CreateEntity
				 * @brief Une entité PROVISOIRE (Invalid si le fil a déjà créé 2^24 entités dans cette époque).
				 * @param key Clé de tri du travail qui écrit (par exemple l'index de l'entité traitée).
				 * @return L'entité provisoire, utilisable dans les commandes suivantes ; Resolve donne la vraie
				 *         après Playback.
				 */
				NkEntityId CreateEntity(uint32 key) noexcept {
					const uint32 threadBuffer = CurrentThreadBuffer();
					ThreadBuffer &f = mThreadBuffers[threadBuffer];
					if (threadBuffer == kMaxThreadBuffers) {
						threading::NkScopedLockMutex guard(mMutex);
						return CreateIn(f, threadBuffer, key);
					}
					return CreateIn(f, threadBuffer, key);
				}

				/**
				 * @fn Destroy
				 * @brief Note la destruction de `e`, jouée par Playback.
				 * @param key Clé de tri du travail qui écrit.
				 * @param e   Entité réelle ou provisoire.
				 */
				void Destroy(uint32 key, NkEntityId e) noexcept {
					Push(key, CommandKind::NK_CommandKind_Destroy, e, NkFunction<void(NkWorld &, NkEntityId)>());
				}

				/**
				 * @fn Add
				 * @brief Note l'ajout du composant T à `e`, joué par Playback.
				 *
				 * Au moment du jeu, les champs NkEntityId réfléchis de la valeur qui désignent des entités
				 * provisoires sont recousus vers les vraies (ForEachEntityRef).
				 * @tparam T Type du composant.
				 * @param key   Clé de tri du travail qui écrit.
				 * @param e     Entité réelle ou provisoire.
				 * @param value Valeur copiée dans la commande (T{} par défaut).
				 */
				template <typename T> void Add(uint32 key, NkEntityId e, const T &value = T{}) noexcept {
					NkParallelCommandBuffer *self = this;
					Push(key, CommandKind::NK_CommandKind_Add, e, [value, self](NkWorld &w, NkEntityId target) {
						w.Add<T>(target, value);
						const ComponentMeta *meta = NkTypeRegistry::Global().Get(NkIdOf<T>());
						T *c = w.Get<T>(target);
						if (meta != nullptr && meta->reflectClass != nullptr && c != nullptr) {
							serialization::ForEachEntityRef(meta->reflectClass, c, [self](NkEntityId &r) {
								if (IsProvisional(r)) {
									r = self->Resolve(r);
								}
							});
						}
					});
				}

				/**
				 * @fn Remove
				 * @brief Note le retrait du composant T de `e`, joué par Playback.
				 * @tparam T Type du composant.
				 * @param key Clé de tri du travail qui écrit.
				 * @param e   Entité réelle ou provisoire.
				 */
				template <typename T> void Remove(uint32 key, NkEntityId e) noexcept {
					Push(key, CommandKind::NK_CommandKind_Remove, e, [](NkWorld &w, NkEntityId target) {
						// Le retrait se rejoue sur la cible.
						w.Remove<T>(target);
					});
				}

				/**
				 * @fn Call
				 * @brief Une commande libre (elle reçoit le monde ; Resolve lui rend les vraies entités).
				 * @param key     Clé de tri du travail qui écrit.
				 * @param command Fonction appelée par Playback avec le monde ; déplacée dans la commande.
				 */
				void Call(uint32 key, NkFunction<void(NkWorld &)> command) noexcept {
					Push(key, CommandKind::NK_CommandKind_Call, NkEntityId::Invalid(),
						 [c = traits::NkMove(command)](NkWorld &w, NkEntityId) mutable {
							 // La commande libre reçoit le monde.
							 c(w);
						 });
				}

				// ── Lecture : le fil principal, aucun écrivain actif ─────────────────────────────────────────
				/**
				 * @fn Resolve
				 * @brief La vraie entité d'une provisoire (après sa création par Playback ; Invalid avant) ; `e` sinon.
				 * @param e Entité provisoire ou réelle.
				 * @return L'entité réelle correspondante, Invalid() si elle n'est pas encore créée, ou `e` tel quel
				 *         s'il n'est pas provisoire.
				 */
				[[nodiscard]] NkEntityId Resolve(NkEntityId e) const noexcept {
					if (!IsProvisional(e)) {
						return e;
					}
					const uint32 threadBuffer = e.index >> 24u;
					const uint32 k = e.index & (kMaxCreatedPerThread - 1u);
					if (threadBuffer > kMaxThreadBuffers ||
						k >= static_cast<uint32>(mRealEntities[threadBuffer].Size())) {
						return NkEntityId::Invalid();
					}
					return mRealEntities[threadBuffer][k];
				}

				/**
				 * @fn Count
				 * @brief Le nombre de commandes en attente, tous fils confondus.
				 * @return La somme des commandes des kMaxThreadBuffers + 1 tampons.
				 */
				[[nodiscard]] nk_usize Count() const noexcept {
					nk_usize n = 0;
					for (uint32 i = 0; i <= kMaxThreadBuffers; ++i) {
						n += mThreadBuffers[i].commands.Size();
					}
					return n;
				}

				/**
				 * @fn Playback
				 * @brief Joue toutes les commandes dans l'ordre (clé, rang d'écriture), puis vide les tampons et ouvre
				 * une nouvelle époque. Rend le nombre de commandes jouées. Une commande sur une entité morte, ou sur
				 * une provisoire pas encore créée (la clé de sa création vient APRÈS), est sautée et comptée.
				 * @param w Monde modifié ; sur le fil principal, aucun écrivain actif.
				 * @return Le nombre de commandes jouées (les sautées sont données par Skipped()).
				 */
				uint32 Playback(NkWorld &w) noexcept {
					NkVector<Ref> order;
					for (uint32 threadBuffer = 0; threadBuffer <= kMaxThreadBuffers; ++threadBuffer) {
						ThreadBuffer &f = mThreadBuffers[threadBuffer];
						for (uint32 i = 0; i < static_cast<uint32>(f.commands.Size()); ++i) {
							order.PushBack(Ref{f.commands[i].key, f.commands[i].index, threadBuffer, i});
						}
						mRealEntities[threadBuffer].Clear();
						mRealEntities[threadBuffer].Resize(f.created, NkEntityId::Invalid());
					}
					if (!order.Empty()) {
						NkSort(order.Data(), order.Data() + order.Size(), [](const Ref &a, const Ref &b) {
							if (a.key != b.key) {
								return a.key < b.key;
							}
							if (a.index != b.index) {
								return a.index < b.index;
							}
							return a.threadBuffer <
								   b.threadBuffer; // (seulement si le contrat est rompu : une clé sur deux fils)
						});
					}
					uint32 played = 0u;
					mSkipped = 0u;
					for (nk_size i = 0; i < order.Size(); ++i) {
						Command &c = mThreadBuffers[order[i].threadBuffer].commands[order[i].i];
						if (c.kind == CommandKind::NK_CommandKind_Create) {
							const NkEntityId real = w.CreateEntity();
							const uint32 threadBuffer = c.entity.index >> 24u;
							const uint32 k = c.entity.index & (kMaxCreatedPerThread - 1u);
							if (threadBuffer <= kMaxThreadBuffers &&
								k < static_cast<uint32>(mRealEntities[threadBuffer].Size())) {
								mRealEntities[threadBuffer][k] = real;
							}
							++played;
							continue;
						}
						if (c.kind == CommandKind::NK_CommandKind_Call) {
							c.fn(w, NkEntityId::Invalid());
							++played;
							continue;
						}
						const NkEntityId e = Resolve(c.entity);
						if (!w.IsAlive(e)) {
							++mSkipped;
							continue;
						}
						if (c.kind == CommandKind::NK_CommandKind_Destroy) {
							w.Destroy(e);
						} else {
							c.fn(w, e);
						}
						++played;
					}
					for (uint32 threadBuffer = 0; threadBuffer <= kMaxThreadBuffers; ++threadBuffer) {
						mThreadBuffers[threadBuffer].commands.Clear();
						mThreadBuffers[threadBuffer].created = 0u;
						mThreadBuffers[threadBuffer].index = 0u;
					}
					mLastThreadBuffers = mThreadBufferCount;
					mThreadBufferCount = 0u;
					mEpoch.Store(NextEpoch());
					return played;
				}

				/**
				 * @fn Skipped
				 * @brief Les commandes sautées au dernier Playback (entité morte, ou provisoire créée trop tard).
				 * @return Leur nombre.
				 */
				[[nodiscard]] uint32 Skipped() const noexcept {
					return mSkipped;
				}

				/**
				 * @fn LastThreadBuffers
				 * @brief Le nombre de fils qui avaient écrit avant le dernier Playback (le banc : la preuve du
				 * parallèle).
				 * @return Le nombre de tampons de fil ouverts pendant l'époque jouée (kMaxThreadBuffers au plus ;
				 *         au-delà, les fils partagent le tampon commun).
				 */
				[[nodiscard]] uint32 LastThreadBuffers() const noexcept {
					return mLastThreadBuffers;
				}

			private:
				enum class CommandKind : uint8 {
					NK_CommandKind_Create,
					NK_CommandKind_Destroy,
					NK_CommandKind_Add,
					NK_CommandKind_Remove,
					NK_CommandKind_Call
				};

				struct Command {
						uint32 key = 0u;
						uint32 index = 0u; // l'ordre d'écriture dans le tampon de ce fil
						CommandKind kind = CommandKind::NK_CommandKind_Call;
						NkEntityId entity;
						NkFunction<void(NkWorld &, NkEntityId)> fn;
				};

				struct ThreadBuffer {
						NkVector<Command> commands;
						uint32 created = 0u;
						uint32 index = 0u;
				};

				struct Ref {
						uint32 key;
						uint32 index;
						uint32 threadBuffer;
						uint32 i;
				};

				struct Cache {
						const NkParallelCommandBuffer *commandBuffer;
						uint32 epoch;
						uint32 threadBuffer;
				};

				// Une époque UNIQUE dans le programme : un tampon détruit puis recréé à la même adresse ne reprend pas
				// le fil d'un autre.
				static uint32 NextEpoch() noexcept {
					static NkAtomic<uint32> sEpochs{1u};
					return sEpochs.FetchAdd(1u);
				}

				// Le tampon de CE fil : pris une fois par fil et par époque, sous verrou ; ensuite sans verrou.
				uint32 CurrentThreadBuffer() noexcept {
					static NKENTSEU_THREAD_LOCAL Cache tCache = {nullptr, 0u, 0u};
					const uint32 ep = mEpoch.Load();
					if (tCache.commandBuffer == this && tCache.epoch == ep) {
						return tCache.threadBuffer;
					}
					threading::NkScopedLockMutex guard(mMutex);
					const uint32 threadBuffer =
						mThreadBufferCount < kMaxThreadBuffers ? mThreadBufferCount++ : kMaxThreadBuffers;
					tCache = Cache{this, ep, threadBuffer};
					return threadBuffer;
				}

				NkEntityId CreateIn(ThreadBuffer &f, uint32 threadBuffer, uint32 key) noexcept {
					if (f.created >= kMaxCreatedPerThread) {
						return NkEntityId::Invalid();
					}
					NkEntityId e;
					e.index = (threadBuffer << 24u) | f.created;
					e.gen = kProvisionalGen;
					++f.created;
					Command c;
					c.key = key;
					c.index = f.index++;
					c.kind = CommandKind::NK_CommandKind_Create;
					c.entity = e;
					f.commands.PushBack(traits::NkMove(c));
					return e;
				}

				void Push(uint32 key, CommandKind kind, NkEntityId e,
						  NkFunction<void(NkWorld &, NkEntityId)> fn) noexcept {
					const uint32 threadBuffer = CurrentThreadBuffer();
					ThreadBuffer &f = mThreadBuffers[threadBuffer];
					Command c;
					c.key = key;
					c.kind = kind;
					c.entity = e;
					c.fn = traits::NkMove(fn);
					if (threadBuffer == kMaxThreadBuffers) {
						threading::NkScopedLockMutex guard(mMutex);
						c.index = f.index++;
						f.commands.PushBack(traits::NkMove(c));
						return;
					}
					c.index = f.index++;
					f.commands.PushBack(traits::NkMove(c));
				}

				ThreadBuffer mThreadBuffers[kMaxThreadBuffers + 1u]; // [kMaxThreadBuffers] : le tampon commun
				NkVector<NkEntityId>
					mRealEntities[kMaxThreadBuffers + 1u]; // les vraies entités des provisoires, par fil
				threading::NkMutex mMutex;
				uint32 mThreadBufferCount = 0u;
				NkAtomic<uint32> mEpoch;
				uint32 mSkipped = 0u;
				uint32 mLastThreadBuffers = 0u;
		};

	} // namespace ecs
} // namespace nkentseu
