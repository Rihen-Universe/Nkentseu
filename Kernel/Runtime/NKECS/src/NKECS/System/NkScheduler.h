// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkScheduler.h
// =============================================================================
// Description :
//   L'ordonnanceur des systèmes de l'ECS et son groupe de fils de travail.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
#pragma once
/**
 * @file NkScheduler.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'ordonnanceur des systèmes : ordre par groupes et dépendances, exécution en parallèle quand les accès
 *        aux composants le permettent.
 * @ingroup ECSSystems
 */
// =============================================================================
// System/NkScheduler.h
// Ordonnancement des systèmes ECS avec parallélisme basé sur un DAG.
//
// Algorithme :
//   1. Collecte les NkSystemDesc de tous les systèmes
//   2. Construit un DAG : arête A→B si A doit s'exécuter avant B
//      (dépendances explicites After<> + conflits d'écriture implicites)
//   3. Tri topologique → ordre d'exécution
//   4. Groupes parallèles : systèmes sans dépendances mutuelles dans le même
//      groupe s'exécutent en parallèle via le job system
//
// Modèle de concurrence :
//   - Thread pool simple (NkThread de NKThreading ; std::thread jusqu'au 26/11/2026)
//   - Un system peut lire en parallèle d'un autre system s'il n'y a pas de write
//   - Les structural changes (Add/Remove) sont toujours différés
// =============================================================================

#include "NKECS/NkECSDefines.h"
#include "NkSystem.h"
#include "NKECS/World/NkWorld.h"
// (26/11/2026, ecs-std) Le lot std:: : <memory>, <vector>, <thread>, <atomic>, <mutex>, <condition_variable>,
// <functional>, <algorithm> et <typeindex> retirés. Le pool de fils passe sur NKThreading (NkThread, NkMutex,
// NkConditionVariable) et NkAtomic, les conteneurs sur NkVector, NkFunction et NkUniquePtr, std::type_index sur
// NkSystemTypeId (NkSystem.h), std::sort sur un tri par insertion STABLE, std::find sur une boucle. Même
// algorithme, ligne pour ligne. Témoins écrits et mesurés AVANT : Engine/Noge/tests/test_ordonnanceur_sans_std.cpp.
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKPlatform/NkCPUFeatures.h" // platform::NkGetLogicalCoreCount

namespace nkentseu {
	namespace ecs {

		// -----------------------------------------------------------------------------
		// NkJobPool — thread pool minimaliste
		// -----------------------------------------------------------------------------

		/**
		 * @class NkJobPool
		 * @brief Un petit groupe de fils de travail : Submit pose un travail, WaitAll attend qu'ils soient tous finis.
		 * @note Les fils sont créés à la construction et rejoints à la destruction (les travaux en file sont
		 *       d'abord terminés). Non copiable.
		 * @ingroup ECSSystems
		 */
		class NkJobPool {
			public:
				// (ecs-std) Le nombre par défaut : les cœurs logiques moins un, au moins un. L'ancien
				// std::max(1u, hardware_concurrency() - 1u) rendait 4 294 967 295 fils quand le nombre était
				// inconnu (0 - 1 en non signé) ; ici, inconnu ou 1 donne 1.
				explicit NkJobPool(uint32 threadCount = 0) noexcept {
					uint32 n = threadCount;
					if (n == 0u) {
						const int32 cores = static_cast<int32>(platform::NkGetLogicalCoreCount());
						n = cores > 1 ? static_cast<uint32>(cores) - 1u : 1u;
					}

					mThreads.Reserve(n);
					for (uint32 i = 0; i < n; ++i)
						mThreads.EmplaceBack([this](void *) {
							// Chaque fil tourne sur la boucle de travail jusqu'à l'arrêt.
							WorkerLoop();
						});
				}

				~NkJobPool() noexcept {
					{
						threading::NkScopedLockMutex lock(mMutex);
						mStopping = true;
					}
					mCv.NotifyAll();
					for (auto &t : mThreads)
						if (t.Joinable())
							t.Join();
				}

				NkJobPool(const NkJobPool &) = delete;
				NkJobPool &operator=(const NkJobPool &) = delete;

				/**
				 * @fn Submit
				 * @brief Met un travail en file et rend la main tout de suite ; un fil libre le prendra.
				 * @param job Fonction à exécuter sur un fil de travail (déplacée dans la file).
				 */
				void Submit(NkFunction<void()> job) noexcept {
					{
						threading::NkScopedLockMutex lock(mMutex);
						mJobs.PushBack(traits::NkMove(job));
						++mPending;
					}
					mCv.NotifyOne();
				}

				/**
				 * @fn WaitAll
				 * @brief Bloque le fil appelant jusqu'à ce que tous les travaux soumis soient terminés.
				 */
				void WaitAll() noexcept {
					threading::NkScopedLockMutex lock(mDoneMutex);
					mDoneCv.WaitUntil(lock, [this] {
						// Plus aucun travail en attente.
						return mPending.Load() == 0;
					});
				}

				/**
				 * @fn ThreadCount
				 * @brief Le nombre de fils de travail.
				 * @return Celui demandé à la construction ; par défaut, les cœurs logiques moins un (au moins 1).
				 */
				[[nodiscard]] uint32 ThreadCount() const noexcept {
					return static_cast<uint32>(mThreads.Size());
				}

			private:
				void WorkerLoop() noexcept {
					while (true) {
						NkFunction<void()> job;
						{
							threading::NkScopedLockMutex lock(mMutex);
							mCv.WaitUntil(lock, [this] {
								// Réveil : un travail est arrivé, ou le groupe s'arrête.
								return !mJobs.Empty() || mStopping;
							});
							if (mStopping && mJobs.Empty())
								return;
							job = traits::NkMove(mJobs.Back());
							mJobs.PopBack();
						}
						job();
						if (--mPending == 0) {
							// ⚠️ LE VERROU AVANT LE REVEIL (2026-09-30). Sans lui, un
							//    reveil pouvait se PERDRE : WaitAll tient mDoneMutex, lit
							//    mPending != 0, et -- avant d'etre endormi -- ce fil passe
							//    a 0 et notifie ; personne n'attend encore, WaitAll
							//    s'endort ensuite pour toujours. Mesure : NogeDemo
							//    --selftest gelait 2 fois sur 12 (pile : le fil principal
							//    dans WaitAll, groupe NK_SystemGroup_Post_Update, tous les ouvriers au
							//    repos). Prendre le verrou ici attend que WaitAll dorme
							//    vraiment (wait le relache atomiquement) : plus de trou.
							threading::NkScopedLockMutex lock(mDoneMutex);
							mDoneCv.NotifyAll();
						}
					}
				}

				NkVector<threading::NkThread> mThreads;
				NkVector<NkFunction<void()>> mJobs;
				threading::NkMutex mMutex;
				threading::NkConditionVariable mCv;
				threading::NkMutex mDoneMutex;
				threading::NkConditionVariable mDoneCv;
				NkAtomic<int32> mPending{0};
				bool mStopping = false;
		};

		// -----------------------------------------------------------------------------
		// NkScheduler — gère l'enregistrement et l'exécution des systèmes
		// -----------------------------------------------------------------------------

		/**
		 * @class NkScheduler
		 * @brief L'ordonnanceur : il possède les systèmes et les fait tourner groupe par groupe à chaque image.
		 *
		 * Dans un groupe, les systèmes actifs sont triés par dépendances, puis lancés par vagues : les
		 * systèmes d'une même vague n'ont pas de dépendance entre eux et peuvent tourner en parallèle.
		 * @note Run et RunFixed se font sur le fil principal ; les changements structurels différés sont
		 *       appliqués après les groupes (NkWorld::FlushDeferred).
		 * @ingroup ECSSystems
		 */
		class NkScheduler {
			public:
				explicit NkScheduler(uint32 jobThreads = 0) noexcept : mJobPool(jobThreads) {
				}

				// ── Enregistrement ────────────────────────────────────────────────────────

				// Enregistre un système typé (instanciation automatique)
				// (ecs-std) new T(...) dans un NkUniquePtr à suppresseur `delete` (comme std::make_unique) ;
				// l'empreinte du type est prise ICI, où T est connu (c'était typeid(*sys), le même type).
				/**
				 * @fn AddSystem
				 * @brief Crée un système de type T et l'enregistre ; l'ordonnanceur le possède.
				 * @tparam T Type du système, dérivé de NkSystem.
				 * @param args Arguments passés au constructeur de T.
				 * @return Référence sur le système créé, valable tant que l'ordonnanceur vit.
				 */
				template <typename T, typename... Args> T &AddSystem(Args &&...args) noexcept {
					static_assert(traits::NkIsBaseOf_v<NkSystem, T>, "T must derive from NkSystem");
					T *raw = new T(traits::NkForward<Args>(args)...);
					RegisterSystem(SystemPtr(raw), NkSystemTypeKey<T>());
					return *raw;
				}

				/**
				 * @fn AddLambda
				 * @brief Enregistre un système fait d'une simple fonction (pour essayer vite).
				 * @param desc Description du système (nom, groupe, priorité, accès).
				 * @param fn   Fonction appelée à chaque exécution du système.
				 * @return Référence sur le NkLambdaSystem créé, possédé par l'ordonnanceur.
				 */
				NkLambdaSystem &AddLambda(NkSystemDesc desc, NkLambdaSystem::ExecFn fn) noexcept {
					NkLambdaSystem *raw = new NkLambdaSystem(traits::NkMove(desc), traits::NkMove(fn));
					RegisterSystem(SystemPtr(raw), NkSystemTypeKey<NkLambdaSystem>());
					return *raw;
				}

				/**
				 * @fn SetEnabled
				 * @brief Active ou coupe le premier système enregistré de type T.
				 * @tparam T Type du système.
				 * @param enabled true pour qu'il tourne, false pour qu'il soit sauté.
				 */
				template <typename T> void SetEnabled(bool enabled) noexcept {
					const NkSystemTypeId tid = NkSystemTypeKey<T>();
					for (auto &entry : mSystems)
						if (entry.typeId == tid) {
							entry.system->SetEnabled(enabled);
							break;
						}
				}

				// ── Initialisation ────────────────────────────────────────────────────────

				// Appelle OnCreate sur tous les systèmes + construit le DAG
				// (25/11/2026, scripts-2) OnCreate une fois par système, actif ou non (comme Unity) ; le
				// monde est retenu pour l'OnCreate des systèmes ajoutés APRÈS Init (RegisterSystem) et
				// pour Shutdown. Avant : un système ajouté après Init n'avait jamais d'OnCreate.
				/**
				 * @fn Init
				 * @brief Appelle OnCreate une fois sur chaque système, puis construit le graphe des dépendances.
				 * @param world Monde retenu pour les OnCreate des systèmes ajoutés plus tard et pour Shutdown.
				 * @note Run et RunFixed l'appellent d'eux-mêmes au premier passage.
				 */
				void Init(NkWorld &world) noexcept {
					mWorld = &world;
					for (auto &entry : mSystems) {
						if (!entry.created) {
							entry.created = true;
							entry.system->OnCreate(world);
						}
					}
					RebuildDAG();
					mInitialized = true;
				}

				// (25/11/2026, scripts-2) OnDestroy de chaque système créé, dans l'ordre INVERSE de leur
				// ajout, une seule fois ; appelé par NkEngineLayer::OnDetach. Avant : jamais appelé.
				/**
				 * @fn Shutdown
				 * @brief Appelle OnDestroy sur chaque système créé, dans l'ordre inverse de leur ajout, une seule fois.
				 * @param world Monde passé à OnDestroy.
				 */
				void Shutdown(NkWorld &world) noexcept {
					for (uint32 i = static_cast<uint32>(mSystems.Size()); i > 0u; --i) {
						SystemEntry &entry = mSystems[i - 1u];
						if (entry.created) {
							entry.created = false;
							entry.system->OnDestroy(world);
						}
					}
					mWorld = nullptr;
				}

				// ── Exécution par frame ───────────────────────────────────────────────────

				/**
				 * @fn Run
				 * @brief Une image : événements en attente, groupes Pre_Update, Update, Post_Update et Render,
				 *        changements différés, puis événements émis pendant l'image.
				 * @note Les groupes sont les valeurs NK_SystemGroup_* de NkSystemGroup, joués dans cet ordre.
				 * @param world Monde mis à jour.
				 * @param dt    Durée de l'image, en secondes, passée aux systèmes.
				 */
				void Run(NkWorld &world, float32 dt) noexcept {
					if (!mInitialized)
						Init(world);

					// 1. Drain des events en attente
					world.DrainEvents();

					// 2. Exécute chaque groupe dans l'ordre
					RunGroup(world, dt, NkSystemGroup::NK_SystemGroup_Pre_Update);
					RunGroup(world, dt, NkSystemGroup::NK_SystemGroup_Update);
					RunGroup(world, dt, NkSystemGroup::NK_SystemGroup_Post_Update);
					RunGroup(world, dt, NkSystemGroup::NK_SystemGroup_Render);

					// 3. Flush des changements structurels différés
					world.FlushDeferred();

					// 4. Drain des events émis pendant la frame
					world.DrainEvents();
				}

				// ── NK_SystemGroup_Fixed_Update (appelé séparément par la boucle de jeu) ─────────────────

				/**
				 * @fn RunFixed
				 * @brief Un pas fixe : le groupe NK_SystemGroup_Fixed_Update, puis les changements différés.
				 * @param world   Monde mis à jour.
				 * @param fixedDt Durée du pas fixe, en secondes ; la boucle de jeu l'appelle à part.
				 */
				void RunFixed(NkWorld &world, float32 fixedDt) noexcept {
					if (!mInitialized)
						Init(world);
					RunGroup(world, fixedDt, NkSystemGroup::NK_SystemGroup_Fixed_Update);
					world.FlushDeferred();
				}

				// ── Statistiques ─────────────────────────────────────────────────────────

				/**
				 * @fn SystemCount
				 * @brief Le nombre de systèmes enregistrés, actifs ou non.
				 * @return Ce nombre.
				 */
				[[nodiscard]] uint32 SystemCount() const noexcept {
					return static_cast<uint32>(mSystems.Size());
				}

				/**
				 * @fn GetSystemName
				 * @brief Le nom d'un système, pour le débogage.
				 * @param index Rang d'enregistrement, de 0 à SystemCount() - 1.
				 * @return Le nom de sa description, ou "<invalid>" si `index` est hors limites.
				 */
				[[nodiscard]] const char *GetSystemName(uint32 index) const noexcept {
					if (index >= mSystems.Size())
						return "<invalid>";
					return mSystems[index].desc.name;
				}

			private:
				// ── Entrée interne ────────────────────────────────────────────────────────

				// (ecs-std) Le suppresseur de std::unique_ptr : `delete` (le destructeur virtuel de NkSystem,
				// l'adresse corrigée même si NkSystem n'est pas la première base). NkDefaultDelete de NKMemory
				// passerait par un allocateur, que `new T` n'a pas employé.
				struct NkSystemDeleter {
						/**
						 * @fn operator()
						 * @brief Détruit un système créé par `new` (destructeur virtuel de NkSystem).
						 * @param system Système à détruire ; nul accepté.
						 */
						void operator()(NkSystem *system) const noexcept {
							delete system;
						}
				};

				using SystemPtr = memory::NkUniquePtr<NkSystem, NkSystemDeleter>;

				struct SystemEntry {
						SystemPtr system;
						NkSystemDesc desc;
						// (ecs-std) était std::type_index typeId{typeid(void)} (le constructeur par défaut manquait
						// à type_index ; fix de compilation du 13/11). L'empreinte a un défaut : 0.
						NkSystemTypeId typeId = 0u;
						NkVector<uint32> dependsOn; // indices dans mSystems
						uint32 index = 0;
						bool created = false; // (25/11/2026, scripts-2) OnCreate reçu, OnDestroy pas encore
				};

				// ── Enregistrement interne ────────────────────────────────────────────────

				// (ecs-std) L'empreinte vient de l'appelant (AddSystem<T>, AddLambda), qui connaît le type
				// construit ; c'était entry.typeId = std::type_index(typeid(*sys)), le même type dynamique.
				void RegisterSystem(SystemPtr sys, NkSystemTypeId typeId) noexcept {
					SystemEntry entry;
					entry.desc = sys->Describe();
					entry.typeId = typeId;
					entry.index = static_cast<uint32>(mSystems.Size());
					entry.system = traits::NkMove(sys);
					mSystems.PushBack(traits::NkMove(entry));
					if (mInitialized) {
						// (25/11/2026, scripts-2) ajouté après Init : son OnCreate maintenant.
						if (mWorld != nullptr) {
							SystemEntry &added = mSystems.Back();
							added.created = true;
							added.system->OnCreate(*mWorld);
						}
						RebuildDAG();
					}
				}

				// ── Construction du DAG ───────────────────────────────────────────────────

				// Vrai si le système `a` déclare After<le type de b> (ordre explicite).
				static bool DeclaresAfter(const SystemEntry &a, const SystemEntry &b) noexcept {
					for (const auto &t : a.desc.afterTypes) {
						if (t == b.typeId)
							return true;
					}
					return false;
				}

				void RebuildDAG() noexcept {
					// 1. Réinitialise les dépendances
					for (auto &e : mSystems)
						e.dependsOn.Clear();

					// 2. Dépendances explicites After<>
					for (uint32 i = 0; i < mSystems.Size(); ++i) {
						for (const auto &afterType : mSystems[i].desc.afterTypes) {
							for (uint32 j = 0; j < mSystems.Size(); ++j) {
								if (i != j && mSystems[j].typeId == afterType)
									mSystems[i].dependsOn.PushBack(j);
							}
						}
					}

					// 3. Conflits d'écriture implicites (dans le même groupe)
					for (uint32 i = 0; i < mSystems.Size(); ++i) {
						for (uint32 j = 0; j < i; ++j) {
							if (mSystems[i].desc.group != mSystems[j].desc.group)
								continue;
							if (mSystems[i].desc.ConflictsWith(mSystems[j].desc)) {
								// j s'exécute avant i si j a une priorité plus basse
								const bool jBeforeI = mSystems[j].desc.priority <= mSystems[i].desc.priority;
								const uint32 after = jBeforeI ? i : j; // celui qui attendrait par cette arête implicite
								const uint32 before = jBeforeI ? j : i;
								// (26/12/2026) L'ordre EXPLICITE l'emporte : si « avant » déclare After<apres>, l'arête
								// implicite dirait l'inverse et formerait un cycle (le groupe était alors abandonné
								// sans rien dire). On ne l'ajoute pas ; l'arête explicite suffit.
								if (!DeclaresAfter(mSystems[before], mSystems[after]))
									mSystems[after].dependsOn.PushBack(before);
							}
						}
					}
				}

				// ── Exécution d'un groupe ─────────────────────────────────────────────────

				void RunGroup(NkWorld &world, float32 dt, NkSystemGroup group) noexcept {
					// Collecte les systèmes du groupe, triés par priorité + dépendances
					NkVector<uint32> toRun;
					for (uint32 i = 0; i < mSystems.Size(); ++i) {
						SystemEntry &e = mSystems[i];
						if (e.desc.group == group && e.system->IsEnabled())
							toRun.PushBack(i);
					}
					if (toRun.Empty())
						return;

					// Tri topologique (Kahn's algorithm)
					const NkVector<uint32> sorted = TopoSort(toRun);
					// (26/12/2026) Les systèmes pris dans un cycle (A après B et B après A) sont écartés du tri : on le
					// dit.
					if (sorted.Size() < toRun.Size()) {
						logger.Error("NkScheduler : cycle de dependances entre systemes, groupe {0} : {1} systeme(s) "
									 "non execute(s)",
									 static_cast<int32>(group), static_cast<int32>(toRun.Size() - sorted.Size()));
					}

					// Exécution par vagues parallèles
					// Chaque vague = ensemble de systèmes sans dépendances entre eux
					NkVector<bool> done;
					done.Resize(mSystems.Size(), false);

					uint32 remaining = static_cast<uint32>(sorted.Size());
					while (remaining > 0) {
						// Collecte les systèmes prêts (toutes leurs dépendances sont done)
						NkVector<uint32> wave;
						for (uint32 idx : sorted) {
							if (done[idx])
								continue;
							bool ready = true;
							for (uint32 dep : mSystems[idx].dependsOn) {
								if (Contains(sorted, dep) && !done[dep]) {
									ready = false;
									break;
								}
							}
							if (ready)
								wave.PushBack(idx);
						}

						if (wave.Empty()) {
							// (26/12/2026) Un vrai cycle (A après B et B après A) : le groupe s'arrête, mais plus en
							// silence.
							logger.Error("NkScheduler : cycle de dependances entre systemes, groupe {0} abandonne ({1} "
										 "systeme(s) non execute(s))",
										 static_cast<int32>(group), static_cast<int32>(remaining));
							break; // cycle de dépendances → abort
						}

						// (25/11/2026, scripts-2) Avant, le PREMIER système de la vague décidait pour tous : un
						// système « runInParallel = false » (une machine de script, qui n'est pas multi-fils)
						// partait sur le fil des tâches dès qu'un système parallèle ouvrait sa vague. La règle
						// de la vague ne change pas ; seuls les systèmes non parallèles d'une vague parallèle
						// tournent maintenant ICI, sur le fil appelant, après les autres.
						if (wave.Size() == 1 || !mSystems[wave[0]].desc.runInParallel) {
							// Exécution séquentielle
							for (uint32 idx : wave) {
								mSystems[idx].system->Execute(world, dt);
								done[idx] = true;
								--remaining;
							}
						} else {
							// Exécution parallèle des systèmes parallèles de cette vague
							// (ecs-std) Ici vivait `std::atomic<uint32> waveCount{wave.size()}`, construit et jamais
							// lu (WaitAll attend déjà toute la vague) : non recopié.
							for (uint32 idx : wave) {
								if (mSystems[idx].desc.runInParallel) {
									mJobPool.Submit([&, idx] {
										// Un travail par système parallèle.
										mSystems[idx].system->Execute(world, dt);
									});
								}
							}
							mJobPool.WaitAll();
							for (uint32 idx : wave) {
								if (!mSystems[idx].desc.runInParallel) {
									mSystems[idx].system->Execute(world, dt);
								}
								done[idx] = true;
								--remaining;
							}
						}
					}
				}

				// Tri topologique (retourne les indices dans l'ordre d'exécution)
				// (ecs-std) std::find(v.begin(), v.end(), x) != v.end()
				[[nodiscard]] static bool Contains(const NkVector<uint32> &v, uint32 x) noexcept {
					for (uint32 y : v) {
						if (y == x) {
							return true;
						}
					}
					return false;
				}

				// (ecs-std) À la place de std::sort : un tri par insertion STABLE, par priorité croissante. À
				// priorité égale, l'ordre d'arrivée (l'ordre d'ajout des systèmes) ; std::sort ne le promettait
				// pas, mais le donnait sur ces petites listes (mesure AVANT de os2 : H puis I, à égalité).
				void SortByPriority(NkVector<uint32> &v) const noexcept {
					for (nk_size i = 1u; i < v.Size(); ++i) {
						const uint32 x = v[i];
						nk_size j = i;
						while (j > 0u && mSystems[x].desc.priority < mSystems[v[j - 1u]].desc.priority) {
							v[j] = v[j - 1u];
							--j;
						}
						v[j] = x;
					}
				}

				NkVector<uint32> TopoSort(const NkVector<uint32> &subset) const noexcept {
					// Calcule le in-degree pour chaque nœud du sous-ensemble
					NkVector<uint32> inDegree;
					inDegree.Resize(mSystems.Size(), 0u);
					for (uint32 idx : subset)
						for (uint32 dep : mSystems[idx].dependsOn)
							if (Contains(subset, dep))
								++inDegree[idx];

					NkVector<uint32> queue, result;
					for (uint32 idx : subset)
						if (inDegree[idx] == 0)
							queue.PushBack(idx);

					// Trie par priorité dans la queue
					SortByPriority(queue);

					while (!queue.Empty()) {
						const uint32 cur = queue[0];
						queue.RemoveAt(0);
						result.PushBack(cur);

						for (uint32 idx : subset) {
							for (uint32 dep : mSystems[idx].dependsOn) {
								if (dep == cur && --inDegree[idx] == 0)
									queue.PushBack(idx);
							}
						}
						SortByPriority(queue);
					}

					return result;
				}

				// ── Données ───────────────────────────────────────────────────────────────

				NkVector<SystemEntry> mSystems;
				NkJobPool mJobPool;
				bool mInitialized = false;
				NkWorld *mWorld = nullptr; // (25/11/2026, scripts-2) retenu par Init, oublié par Shutdown
		};

	} // namespace ecs
} // namespace nkentseu
