// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkRenderGraph.cpp  — NKRenderer v5.0
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
#include "NkRenderGraph.h"
#include "NKCore/Text/NkSnprintf.h"
#include <cstdlib>
#include "NKLogger/NkLog.h"
#include <cstring>
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace renderer {

		// (18/11/2026) LE CHRONO GPU PAR PASSE (plan du rendu temps reel, etape 3).
		// NK_CHRONO_PASSES=<n> : chaque passe du graphe est encadree de deux horodatages GPU (NkICommandBuffer::
		// WriteTimestamp ; Vulkan : NkVulkanDevice, OpenGL : NkOpenglTimestamp.cpp) ; toutes les n images, le journal
		// rend la moyenne de chaque passe (« [CHRONO-GPU] »). Un chrono par NOM de passe, a partir de l'indice 16 (0 a
		// 15 : la frame, la passe VFX, le profil du SPH). Sans la variable : rien n'est ecrit, rien n'est cree.
		// NK_CHRONO_PASSES_MUTATION=1 : chaque passe est chronometree VIDE (les deux horodatages se suivent, la passe
		// s'execute apres) -- la contre-epreuve du banc : toutes les passes doivent rendre ~0.
		namespace {
			constexpr uint32 kChronoBase = 16, kChronoMax = 48;

			struct PassTimer {
					char name[48];
					float64 msSum;
					uint32 n;
			};

			PassTimer sChronos[kChronoMax];
			uint32 sChronoNb = 0, sChronoImage = 0;

			// (19/12/2026) A2, LE VIDAGE DU GRAPHE (NK_GRAPHE_VIDAGE=1) : les aretes a la compilation, les
			// passes triees et les barrieres posees PAR LE GRAPHE pendant les 3 premieres images (lignes «
			// [GRAPHE-VIDAGE] »). Sert a prouver qu'une declaration neuve n'ajoute que ses aretes. Sans la variable :
			// rien n'est ecrit.
			bool GraphFlush() {
				static int32 v = -1;
				if (v < 0)
					v = env::GetEnvVar("NK_GRAPHE_VIDAGE") != nullptr ? 1 : 0;
				return v == 1;
			}

			// vrai pendant les images ou le vidage ecrit les barrieres (posee par Execute)
			bool sVidageImage = false;

			const char *StateName(NkResourceState s) {
				switch (s) {
					case NkResourceState::NK_ResourceState_Undefined:
						return "UNDEFINED";
					case NkResourceState::NK_ResourceState_Shader_Read:
						return "SHADER_READ";
					case NkResourceState::NK_ResourceState_Render_Target:
						return "RENDER_TARGET";
					case NkResourceState::NK_ResourceState_Depth_Write:
						return "DEPTH_WRITE";
					case NkResourceState::NK_ResourceState_Unordered_Access:
						return "UNORDERED_ACCESS";
					case NkResourceState::NK_ResourceState_Present:
						return "PRESENT";
					default:
						return "AUTRE";
				}
			}

			int32 ChronoPeriod() {
				static int32 p = -1;
				if (p < 0) {
					p = 0;
					if (const char *v = env::GetEnvVar("NK_CHRONO_PASSES"))
						for (const char *c = v; *c >= '0' && *c <= '9'; ++c)
							p = p * 10 + (*c - '0');
				}
				return p;
			}

			int32 ChronoSlot(const char *name) {
				for (uint32 i = 0; i < sChronoNb; ++i) {
					uint32 k = 0;
					while (k < 47 && name[k] && sChronos[i].name[k] == name[k])
						++k;
					if (sChronos[i].name[k] == name[k] || k == 47)
						return (int32)i;
				}
				if (sChronoNb >= kChronoMax)
					return -1;
				PassTimer &c = sChronos[sChronoNb];
				uint32 k = 0;
				for (; k < 47 && name[k]; ++k)
					c.name[k] = name[k];
				c.name[k] = 0;
				c.msSum = 0.0;
				c.n = 0;
				return (int32)sChronoNb++;
			}

			// (15/12/2026, A3 (d)) L'INSTRUMENT SE JUGE LUI-MEME, sur l'horloge de la carte. Pour un releve ou
			// CHAQUE passe a rendu exactement une mesure (une seule image), on garde les intervalles [t0, t1] et on en
			// tire : la REUNION (le temps ou la carte travaille a au moins une passe), le CHEVAUCHEMENT (somme -
			// reunion : 0 si les horodatages sont justes, car les passes d'un tampon s'executent l'une apres l'autre),
			// l'ETENDUE (de la premiere passe a la fin de la derniere) et la PERIODE (debut de cette image - debut de
			// l'image precedente jugee, ramenee a une image). Le critere (d) comparait la somme au temps de l'image
			// MESURE SUR LE CPU : sous DX11 la somme le depassait (10,36 ms contre 9,02) ; la periode de la carte dit
			// si c'est le CPU qui court devant la carte (file d'attente) ou les intervalles qui se recouvrent
			// (instrument faux). Rien de plus sans NK_CHRONO_PASSES.
			struct ChronoImage {
					float64 reunionMs, chevauchementMs, extentMs, periodMs;
					uint32 n, nPeriod;
					uint64 previousStart;
					uint32 imagePrec;
			};

			ChronoImage sChronoImg = {0.0, 0.0, 0.0, 0.0, 0u, 0u, 0ull, 0u};

			void ChronoJudgeImage(const uint64 *t0, const uint64 *t1, uint32 nb, float64 ns) {
				if (nb == 0)
					return;
				// tri par debut (insertion : 48 passes au plus)
				uint64 a[kChronoMax], b[kChronoMax];
				for (uint32 i = 0; i < nb; ++i) {
					uint32 j = i;
					while (j > 0 && a[j - 1] > t0[i]) {
						a[j] = a[j - 1];
						b[j] = b[j - 1];
						--j;
					}
					a[j] = t0[i];
					b[j] = t1[i];
				}
				uint64 sum = 0, reunion = 0, maxEnd = 0;
				uint64 cd = a[0], cf = b[0];
				for (uint32 i = 0; i < nb; ++i) {
					sum += b[i] - a[i];
					if (b[i] > maxEnd)
						maxEnd = b[i];
					if (i == 0)
						continue;
					if (a[i] > cf) {
						reunion += cf - cd;
						cd = a[i];
						cf = b[i];
					} else if (b[i] > cf) {
						cf = b[i];
					}
				}
				reunion += cf - cd;
				sChronoImg.reunionMs += (float64)reunion * ns * 1e-6;
				sChronoImg.chevauchementMs += (float64)(sum - reunion) * ns * 1e-6;
				sChronoImg.extentMs += (float64)(maxEnd - a[0]) * ns * 1e-6;
				++sChronoImg.n;
				// la periode : entre deux images jugees, divisee par le nombre d'images du graphe entre elles
				if (sChronoImg.previousStart != 0ull && a[0] > sChronoImg.previousStart &&
					sChronoImage > sChronoImg.imagePrec) {
					sChronoImg.periodMs += (float64)(a[0] - sChronoImg.previousStart) * ns * 1e-6 /
										   (float64)(sChronoImage - sChronoImg.imagePrec);
					++sChronoImg.nPeriod;
				}
				sChronoImg.previousStart = a[0];
				sChronoImg.imagePrec = sChronoImage;
			}

			// les resultats arrives (images precedentes), puis le rapport toutes les n images
			void ChronoCollect(NkIDevice *dev) {
				const int32 period = ChronoPeriod();
				if (period <= 0 || !dev)
					return;
				const float64 ns = (float64)dev->GetTimestampPeriodNs();
				uint64 img0[kChronoMax], img1[kChronoMax]; // le dernier intervalle de chaque passe
				uint32 imgNb = 0;
				bool imgOne = sChronoNb > 0;
				for (uint32 i = 0; i < sChronoNb; ++i) {
					uint64 t0 = 0, t1 = 0;
					uint32 lus = 0;
					while (dev->GetTimestampResult(kChronoBase + i, t0, t1))
						if (t1 >= t0) {
							sChronos[i].msSum += (float64)(t1 - t0) * ns * 1e-6;
							++sChronos[i].n;
							++lus;
							img0[imgNb] = t0;
							img1[imgNb] = t1;
						}
					if (lus == 1u)
						++imgNb;
					else
						imgOne = false; // aucune mesure, ou plusieurs images dans ce releve : l'image n'est pas jugee
				}
				// NK_CHRONO_IMAGE_MUTATION=1 (la contre-epreuve de l'instrument) : la passe la plus longue est comptee
				// DEUX fois, un recouvrement fabrique ; le chevauchement rapporte doit valoir sa duree, la reunion ne
				// doit pas bouger.
				static const bool sImgMutation = env::GetEnvVar("NK_CHRONO_IMAGE_MUTATION") != nullptr;
				if (imgOne && imgNb == sChronoNb && sImgMutation && imgNb < kChronoMax) {
					uint32 worst = 0;
					for (uint32 i = 1; i < imgNb; ++i)
						if (img1[i] - img0[i] > img1[worst] - img0[worst])
							worst = i;
					img0[imgNb] = img0[worst];
					img1[imgNb] = img1[worst];
					ChronoJudgeImage(img0, img1, imgNb + 1u, ns);
				} else if (imgOne && imgNb == sChronoNb)
					ChronoJudgeImage(img0, img1, imgNb, ns);
				if (++sChronoImage % (uint32)period != 0)
					return;
				float64 total = 0.0;
				for (uint32 i = 0; i < sChronoNb; ++i) {
					const PassTimer &c = sChronos[i];
					const float64 moy = c.n > 0 ? c.msSum / (float64)c.n : 0.0;
					total += moy;
					char line[160];
					NkSnprintf(line, sizeof(line), "[CHRONO-GPU] image %u : passe %-24s %8.4f ms (%u mesures)\n",
							   sChronoImage, c.name, moy, c.n);
					logger.Info("{0}", line);
				}
				char line[96];
				NkSnprintf(line, sizeof(line), "[CHRONO-GPU] image %u : TOTAL des passes %8.4f ms\n", sChronoImage,
						   total);
				logger.Info("{0}", line);
				{ // l'instrument juge par lui-meme (voir ChronoJudgeImage)
					const float64 k = sChronoImg.n > 0 ? 1.0 / (float64)sChronoImg.n : 0.0;
					char l2[200];
					NkSnprintf(
						l2, sizeof(l2),
						"[CHRONO-GPU] image %u : CARTE reunion %8.4f ms, chevauchement %8.4f ms, etendue %8.4f ms, "
						"periode %8.4f ms (%u images jugees, %u periodes)\n",
						sChronoImage, sChronoImg.reunionMs * k, sChronoImg.chevauchementMs * k, sChronoImg.extentMs * k,
						sChronoImg.nPeriod > 0 ? sChronoImg.periodMs / (float64)sChronoImg.nPeriod : 0.0, sChronoImg.n,
						sChronoImg.nPeriod);
					logger.Info("{0}", l2);
					sChronoImg.reunionMs = sChronoImg.chevauchementMs = sChronoImg.extentMs = sChronoImg.periodMs = 0.0;
					sChronoImg.n = sChronoImg.nPeriod = 0u;
				}
				for (uint32 i = 0; i < sChronoNb; ++i) {
					sChronos[i].msSum = 0.0;
					sChronos[i].n = 0;
				}
			}
		} // namespace

		// (09/12/2026) le chrono d'une passe hors du graphe (voir NkRenderGraph.h) : le meme debut et
		// la meme fin que les passes du graphe (Execute), la meme contre-epreuve
		int32 NkRenderGraph::ChronoBeginOutside(NkICommandBuffer *cmd, const char *name) {
			if (!cmd || !name || ChronoPeriod() <= 0)
				return -1;
			const int32 chrono = ChronoSlot(name);
			if (chrono < 0)
				return -1;
			cmd->WriteTimestamp(2u * (kChronoBase + (uint32)chrono));
			if (env::GetEnvVar("NK_CHRONO_PASSES_MUTATION") != nullptr) {
				cmd->WriteTimestamp(2u * (kChronoBase + (uint32)chrono) + 1u);
				return -1;
			}
			return chrono;
		}

		void NkRenderGraph::ChronoEndOutside(NkICommandBuffer *cmd, int32 chrono) {
			if (cmd && chrono >= 0)
				cmd->WriteTimestamp(2u * (kChronoBase + (uint32)chrono) + 1u);
		}

		NkRenderGraph::NkRenderGraph(NkIDevice *device) : mDevice(device) {
		}

		NkRenderGraph::~NkRenderGraph() {
			Reset();
		}

		// =====================================================================
		// Resource declaration
		// =====================================================================
		NkGraphResId NkRenderGraph::ImportTexture(const NkString &name, NkTextureHandle tex,
												  NkResourceState initialState, const NkTextureDesc &desc) {
			GraphResource r;
			r.name = name;
			r.texture = tex;
			r.currentState = initialState;
			r.initialState = initialState;
			r.isImported = true;
			r.isBuffer = false;
			r.transientDesc = desc; // format/taille (pour FBO/RP custom si import = attachement)
			NkGraphResId id = NextResId();
			mResources.PushBack(r);
			mResByName.Insert(name, id);
			return id;
		}

		NkGraphResId NkRenderGraph::ImportBuffer(const NkString &name, NkBufferHandle buf,
												 NkResourceState initialState) {
			GraphResource r;
			r.name = name;
			r.buffer = buf;
			r.currentState = initialState;
			r.initialState = initialState;
			r.isImported = true;
			r.isBuffer = true;
			NkGraphResId id = NextResId();
			mResources.PushBack(r);
			mResByName.Insert(name, id);
			return id;
		}

		NkGraphResId NkRenderGraph::CreateTransient(const NkString &name, const NkTextureDesc &desc) {
			GraphResource r;
			r.name = name;
			r.transientDesc = desc;
			r.isTransient = true;
			r.isBuffer = false;
			r.currentState = NkResourceState::NK_ResourceState_Undefined;
			r.initialState = NkResourceState::NK_ResourceState_Undefined;
			NkGraphResId id = NextResId();
			mResources.PushBack(r);
			mResByName.Insert(name, id);
			return id;
		}

		NkGraphResId NkRenderGraph::FindByName(const NkString &name) const {
			auto *p = mResByName.Find(name);
			return p ? *p : NK_INVALID_RES_ID;
		}

		NkTextureHandle NkRenderGraph::GetResourceTexture(NkGraphResId id) const {
			const auto *r = FindRes(id);
			if (!r || r->isBuffer)
				return {};
			return r->texture;
		}

		NkRenderPassHandle NkRenderGraph::GetPassRenderPass(const NkString &passName) const {
			// Le FB est cree au 1er Execute (pas a Compile), donc cet appel
			// retourne {} pour la premiere frame avant que la pass ait tourne.
			//
			// NB : on ne peut pas utiliser mFBCache.Find(passName) car il y a
			// un bug NkHashMap<NkString, ...>::Find qui renvoie nullptr meme
			// quand l'entree existe (vu en runtime : iterator trouve le name
			// mais Find retourne null). Workaround : iterer et comparer.
			// TODO : fixer le bug NkHashMap puis revenir au Find direct.
			if (!mDevice)
				return NkRenderPassHandle{};
			for (auto it = mFBCache.begin(); it != mFBCache.end(); ++it) {
				if (it->First == passName) {
					if (!it->Second.IsValid())
						return NkRenderPassHandle{};
					return mDevice->GetFramebufferRenderPass(it->Second);
				}
			}
			return NkRenderPassHandle{};
		}

		// =====================================================================
		// Pass declaration
		// =====================================================================
		NkPassBuilder &NkRenderGraph::AddPass(const NkString &name, NkPassType type) {
			NkPassBuilder b;
			b.name = name;
			b.type = type;
			mPasses.PushBack(b);
			mCompiled = false;
			return mPasses[mPasses.Size() - 1];
		}

		NkPassBuilder &NkRenderGraph::AddComputePass(const NkString &name) {
			return AddPass(name, NkPassType::NK_PassType_Compute);
		}

		NkPassBuilder &NkRenderGraph::AddPostProcessPass(const NkString &name) {
			return AddPass(name, NkPassType::NK_PassType_Post_Process);
		}

		// =====================================================================
		// Lookup helpers
		// =====================================================================
		NkRenderGraph::GraphResource *NkRenderGraph::FindRes(NkGraphResId id) {
			if (id == NK_INVALID_RES_ID)
				return nullptr;
			uint32 idx = id - 1;
			if (idx >= (uint32)mResources.Size())
				return nullptr;
			return &mResources[idx];
		}

		const NkRenderGraph::GraphResource *NkRenderGraph::FindRes(NkGraphResId id) const {
			if (id == NK_INVALID_RES_ID)
				return nullptr;
			uint32 idx = id - 1;
			if (idx >= (uint32)mResources.Size())
				return nullptr;
			return &mResources[idx];
		}

		// =====================================================================
		// Topological sort (Kahn) + detection de cycles.
		//
		// Une passe A depend d'une passe B (B doit s'executer avant A) ssi A
		// lit (reads ou attachment color/depth) une ressource que B ecrit en
		// dernier. On construit le graphe de dependances, on calcule les
		// in-degrees, on traite la file FIFO des passes a in-degree 0, on
		// verifie qu'on a bien traite toutes les passes (sinon : cycle).
		//
		// L'ordre relatif de declaration est conserve pour les passes
		// independantes (FIFO stable), pour rester predictible cote utilisateur.
		// =====================================================================
		bool NkRenderGraph::TopoSort() {
			const uint32 N = (uint32)mPasses.Size();
			mSorted.Clear();
			mSorted.Reserve(N);

			if (N == 0)
				return true;

			// Pour chaque ressource : index du dernier pass qui l'ecrit.
			// -1 si pas encore ecrite (resource importee : producteur "externe").
			const uint32 R = (uint32)mResources.Size();
			NkVector<int32> lastWriter;
			lastWriter.Resize(R);
			for (uint32 i = 0; i < R; i++)
				lastWriter[i] = -1;

			auto resIdx = [](NkGraphResId rid) -> int32 {
				// Rang d'une ressource, ou -1.
				return (rid == NK_INVALID_RES_ID) ? -1 : (int32)(rid - 1);
			};

			// Collecte des dependances : adj[B] contient les passes qui dependent de B.
			NkVector<NkVector<uint32>> adj;
			adj.Resize(N);
			NkVector<uint32> inDegree;
			inDegree.Resize(N);
			for (uint32 i = 0; i < N; i++)
				inDegree[i] = 0;

			for (uint32 pi = 0; pi < N; pi++) {
				NkPassBuilder &p = mPasses[pi];
				if (!p.enabled)
					continue;

				// Cette passe lit chaque resource de reads / colors (load=LOAD) / depth (load=LOAD).
				// Pour chaque resource lue, on cree une arete (lastWriter -> pi).
				auto AddDep = [&](int32 ri) {
					if (ri < 0 || ri >= (int32)R)
						return;
					int32 wri = lastWriter[ri];
					if (wri < 0)
						return; // ressource importee, pas de pass producteur
					if ((uint32)wri == pi)
						return; // self-loop : on ignore
					adj[(uint32)wri].PushBack(pi);
					inDegree[pi]++;
					// (19/12/2026) le vidage du graphe (NK_GRAPHE_VIDAGE) : chaque arete, a la compilation
					if (GraphFlush())
						logger.Info("[GRAPHE-VIDAGE] arete {0} -> {1} ({2})\n", mPasses[(uint32)wri].name, p.name,
									mResources[(uint32)ri].name);
				};

				for (auto rid : p.reads)
					AddDep(resIdx(rid));
				for (auto &ca : p.colors) {
					if (ca.loadOp == NkLoadOp::NK_LoadOp_Load)
						AddDep(resIdx(ca.resId));
				}
				if (p.hasDepth && p.depth.loadOp == NkLoadOp::NK_LoadOp_Load)
					AddDep(resIdx(p.depth.resId));

				// Apres avoir resolu les dependances de cette passe, on l'enregistre comme
				// dernier writer de ses outputs.
				for (auto &ca : p.colors)
					if (resIdx(ca.resId) >= 0)
						lastWriter[resIdx(ca.resId)] = (int32)pi;
				if (p.hasDepth)
					if (resIdx(p.depth.resId) >= 0)
						lastWriter[resIdx(p.depth.resId)] = (int32)pi;
				for (auto rid : p.storageWrites)
					if (resIdx(rid) >= 0)
						lastWriter[resIdx(rid)] = (int32)pi;
				// (19/12/2026) A2 : l'ecriture faite par le rappel (WritesExterne) fait aussi un ecrivain
				for (auto rid : p.externalWrites)
					if (resIdx(rid) >= 0)
						lastWriter[resIdx(rid)] = (int32)pi;
			}

			// Kahn : queue stable (FIFO sur l'index de declaration).
			NkVector<uint32> queue;
			queue.Reserve(N);
			for (uint32 i = 0; i < N; i++) {
				if (mPasses[i].enabled && inDegree[i] == 0)
					queue.PushBack(i);
			}

			uint32 head = 0;
			while (head < (uint32)queue.Size()) {
				uint32 cur = queue[head++];
				mSorted.PushBack(&mPasses[cur]);
				for (uint32 nxt : adj[cur]) {
					if (--inDegree[nxt] == 0)
						queue.PushBack(nxt);
				}
			}

			// Si on n'a pas traite toutes les passes activees -> cycle
			uint32 enabledCount = 0;
			for (uint32 i = 0; i < N; i++)
				if (mPasses[i].enabled)
					enabledCount++;
			if ((uint32)mSorted.Size() != enabledCount) {
				NkRSetLastError(NkRResult::NK_RResult_Err_Validation_Failed, "NkRenderGraph::TopoSort cycle detected");
				return false;
			}
			return true;
		}

		// =====================================================================
		// Pass culling : eliminer les passes dont AUCUN output n'est consomme.
		//
		// Algorithme :
		//   1. Marquer comme "alive" toute resource importee dont l'etat final
		//      est PRESENT (ou tout ce qui est imported : c'est un output exterieur).
		//   2. Repeter : pour chaque passe ecrivant une resource alive, marquer
		//      la passe alive et marquer toutes ses inputs alive.
		//   3. Iterate jusqu'au point fixe.
		//   4. Desactiver les passes non alive.
		// =====================================================================
		void NkRenderGraph::CullDeadPasses() {
			const uint32 N = (uint32)mPasses.Size();
			const uint32 R = (uint32)mResources.Size();
			if (N == 0 || R == 0)
				return;

			NkVector<bool> aliveRes;
			aliveRes.Resize(R);
			NkVector<bool> alivePass;
			alivePass.Resize(N);
			for (uint32 i = 0; i < R; i++)
				aliveRes[i] = mResources[i].isImported;
			for (uint32 i = 0; i < N; i++)
				alivePass[i] = mPasses[i].alwaysExecute;

			auto resIdx = [](NkGraphResId rid) -> int32 {
				// Rang d'une ressource, ou -1.
				return (rid == NK_INVALID_RES_ID) ? -1 : (int32)(rid - 1);
			};

			bool changed = true;
			while (changed) {
				changed = false;
				for (uint32 pi = 0; pi < N; pi++) {
					NkPassBuilder &p = mPasses[pi];
					if (!p.enabled || alivePass[pi])
						continue;

					bool writesAlive = false;
					for (auto &ca : p.colors) {
						int32 i = resIdx(ca.resId);
						if (i >= 0 && aliveRes[i]) {
							writesAlive = true;
							break;
						}
					}
					if (!writesAlive && p.hasDepth) {
						int32 i = resIdx(p.depth.resId);
						if (i >= 0 && aliveRes[i])
							writesAlive = true;
					}
					if (!writesAlive)
						for (auto rid : p.storageWrites) {
							int32 i = resIdx(rid);
							if (i >= 0 && aliveRes[i]) {
								writesAlive = true;
								break;
							}
						}
					// (19/12/2026) A2 : une ecriture faite par le rappel garde aussi la passe en vie
					if (!writesAlive)
						for (auto rid : p.externalWrites) {
							int32 i = resIdx(rid);
							if (i >= 0 && aliveRes[i]) {
								writesAlive = true;
								break;
							}
						}

					if (writesAlive) {
						alivePass[pi] = true;
						for (auto rid : p.reads) {
							int32 i = resIdx(rid);
							if (i >= 0 && !aliveRes[i]) {
								aliveRes[i] = true;
								changed = true;
							}
						}
						for (auto &ca : p.colors) {
							int32 i = resIdx(ca.resId);
							if (i >= 0 && !aliveRes[i] && ca.loadOp == NkLoadOp::NK_LoadOp_Load) {
								aliveRes[i] = true;
								changed = true;
							}
						}
						if (p.hasDepth && p.depth.loadOp == NkLoadOp::NK_LoadOp_Load) {
							int32 i = resIdx(p.depth.resId);
							if (i >= 0 && !aliveRes[i]) {
								aliveRes[i] = true;
								changed = true;
							}
						}
						changed = true;
					}
				}
			}

			// Desactive les passes non alive
			for (uint32 pi = 0; pi < N; pi++) {
				if (!alivePass[pi])
					mPasses[pi].enabled = false;
			}
		}

		// =====================================================================
		// Allocation des transients
		// =====================================================================
		bool NkRenderGraph::AllocateTransients() {
			for (uint32 ri = 0; ri < (uint32)mResources.Size(); ++ri) {
				auto &res = mResources[ri];
				if (res.isTransient && !res.isBuffer && !res.texture.IsValid()) {
					// Valeur de clear OPTIMISÉE (D3D12 #820) : on cherche la passe qui écrit
					// ce transient avec loadOp=CLEAR et on copie sa couleur/depth dans le desc
					// → la creation du RT reçoit la BONNE valeur optimisée → 0 warning #820,
					// clear rapide, plus de flood de logs (qui tuait les FPS).
					NkGraphResId myId = ri + 1;
					for (auto &pass : mPasses) {
						for (auto &ca : pass.colors) {
							if (ca.resId == myId && ca.loadOp == NkLoadOp::NK_LoadOp_Clear) {
								res.transientDesc.optClearColor = {ca.clearRGBA.x, ca.clearRGBA.y, ca.clearRGBA.z,
																   ca.clearRGBA.w};
							}
						}
						if (pass.hasDepth && pass.depth.resId == myId &&
							pass.depth.loadOp == NkLoadOp::NK_LoadOp_Clear) {
							res.transientDesc.optClearDepth = pass.depth.clearDepth;
						}
					}
					res.texture = mDevice->CreateTexture(res.transientDesc);
					if (!res.texture.IsValid()) {
						NkRSetLastError(NkRResult::NK_RResult_Err_Out_Of_Memory,
										"NkRenderGraph : transient texture creation failed");
						return false;
					}
				}
			}
			return true;
		}

		// =====================================================================
		// Compile
		// =====================================================================
		NkRResult NkRenderGraph::Compile() {
			if (!AllocateTransients())
				return NkRResult::NK_RResult_Err_Out_Of_Memory;
			if (!TopoSort())
				return NkRResult::NK_RResult_Err_Validation_Failed;
			CullDeadPasses();
			mCompiled = true;
			return NkRResult::NK_RResult_OK;
		}

		// =====================================================================
		// Barrier insertion
		// =====================================================================
		void NkRenderGraph::TransitionResource(NkICommandBuffer *cmd, GraphResource &res, NkResourceState newState) {
			if (res.currentState == newState)
				return;
			// (19/12/2026) le vidage : chaque barriere posee par le graphe, aux 3 premieres images
			if (sVidageImage)
				logger.Info("[GRAPHE-VIDAGE]   barriere {0} : {1} -> {2}\n", res.name, StateName(res.currentState),
							StateName(newState));
			if (res.isBuffer) {
				if (res.buffer.IsValid()) {
					NkBufferBarrier b{res.buffer, res.currentState, newState,
									  NkPipelineStage::NK_PipelineStage_All_Commands,
									  NkPipelineStage::NK_PipelineStage_All_Commands};
					cmd->Barrier(&b, 1, nullptr, 0);
				}
			} else {
				if (res.texture.IsValid())
					cmd->TextureBarrier(res.texture, res.currentState, newState);
			}
			res.currentState = newState;
		}

		void NkRenderGraph::InsertBarriers(NkICommandBuffer *cmd, NkPassBuilder &pass) {
			// Reads -> SHADER_READ
			for (NkGraphResId rid : pass.reads) {
				if (auto *r = FindRes(rid))
					TransitionResource(cmd, *r, NkResourceState::NK_ResourceState_Shader_Read);
			}
			// Color attachments -> RENDER_TARGET
			for (auto &ca : pass.colors) {
				if (auto *r = FindRes(ca.resId))
					TransitionResource(cmd, *r, NkResourceState::NK_ResourceState_Render_Target);
			}
			// Depth attachment -> DEPTH_WRITE (ou DEPTH_READ si store-op==DONT_CARE+load==LOAD ?
			// pour simplicite : DEPTH_WRITE)
			if (pass.hasDepth) {
				if (auto *r = FindRes(pass.depth.resId))
					TransitionResource(cmd, *r, NkResourceState::NK_ResourceState_Depth_Write);
			}
			// Storage writes -> UNORDERED_ACCESS
			for (NkGraphResId rid : pass.storageWrites) {
				if (auto *r = FindRes(rid))
					TransitionResource(cmd, *r, NkResourceState::NK_ResourceState_Unordered_Access);
			}
		}

		// =====================================================================
		// Execute
		// =====================================================================
		NkRResult NkRenderGraph::Execute(NkICommandBuffer *cmd) {
			if (!cmd)
				return NkRResult::NK_RResult_Err_Invalid_Argument;
			if (!mCompiled) {
				NkRResult r = Compile();
				if (!NkROk(r))
					return r;
			}

			// Dimensions du target — pour OpenGL on utilise le default framebuffer
			// du swapchain. Vulkan/DX12 utiliseront un FB dedie cree par le graph.
			const uint32 swW = mDevice->GetSwapchainWidth();
			const uint32 swH = mDevice->GetSwapchainHeight();

			static int sFrameCounter = 0;
			const bool logFrame = (sFrameCounter++ < 3);
			// (18/11/2026) le chrono GPU par passe : les resultats arrives, et la contre-epreuve (passes VIDES)
			ChronoCollect(mDevice);
			static const bool emptyTimer = env::GetEnvVar("NK_CHRONO_PASSES_MUTATION") != nullptr;
			if (logFrame)
				logger.Info("[NkRenderGraph] Execute frame={0} : passes={1} swap={2}x{3}\n", (uint32)sFrameCounter,
							(uint32)mSorted.Size(), swW, swH);

			// Detecter l'index de la DERNIERE pass qui ecrit dans le swapchain.
			// Cette pass aura son color finalLayout=PRESENT_SRC_KHR pour que le
			// vkQueuePresentKHR accepte l'image. Les autres passes swapchain
			// gardent finalLayout=COLOR_ATTACHMENT_OPTIMAL.
			int32 lastSwapchainPassIdx = -1;
			for (int32 i = (int32)mSorted.Size() - 1; i >= 0; --i) {
				auto &p = *mSorted[(uint32)i];
				if (!p.enabled || !p.execute)
					continue;
				if (p.colors.Empty())
					continue;
				bool writesSwap = false;
				for (auto &ca : p.colors) {
					if (auto *r = FindRes(ca.resId)) {
						// Vraie swapchain = import SANS handle (texture null). Un import
						// AVEC handle (offscreen editeur) est un RT externe, pas la swapchain.
						if (!r->isTransient && !r->texture.IsValid()) {
							writesSwap = true;
							break;
						}
					}
				}
				if (writesSwap) {
					lastSwapchainPassIdx = i;
					break;
				}
			}

			int32 currentPassIdx = -1;
			for (NkPassBuilder *passPtr : mSorted) {
				++currentPassIdx;
				NkPassBuilder &pass = *passPtr;
				if (logFrame)
					logger.Info("[NkRenderGraph]   pass '{0}' enabled={1} hasExecute={2} colors={3} hasDepth={4}\n",
								pass.name, pass.enabled, (bool)pass.execute, (uint32)pass.colors.Size(), pass.hasDepth);
				// (19/12/2026) le vidage : la passe dans l'ordre trie, ses barrieres suivent
				sVidageImage = logFrame && GraphFlush();
				if (sVidageImage)
					logger.Info("[GRAPHE-VIDAGE] image {0} passe {1}{2}\n", (uint32)sFrameCounter, pass.name,
								(!pass.enabled || !pass.execute) ? " (eteinte)" : "");
				if (!pass.enabled || !pass.execute)
					continue;

				// (18/11/2026) le chrono GPU de la passe (NK_CHRONO_PASSES, voir en tete) : son debut
				int32 chrono = ChronoPeriod() > 0 ? ChronoSlot(pass.name.CStr()) : -1;
				if (chrono >= 0) {
					cmd->WriteTimestamp(2u * (kChronoBase + (uint32)chrono));
					if (emptyTimer) {
						cmd->WriteTimestamp(2u * (kChronoBase + (uint32)chrono) + 1u);
						chrono = -1;
					}
				}

				// 1. Barrieres d'entree
				InsertBarriers(cmd, pass);

				// Pas de RenderPass automatique pour les passes compute, ni pour
				// les passes "callback-only" (sans attachments declares — utile
				// quand le sous-systeme gere son propre FBO, ex : NkShadowSystem).
				bool needsRP =
					(pass.type != NkPassType::NK_PassType_Compute) && (!pass.colors.Empty() || pass.hasDepth);
				if (needsRP) {
					// Setup des valeurs de clear (consommees par BeginRenderPass)
					if (!pass.colors.Empty()) {
						const auto &c0 = pass.colors[0];
						if (c0.loadOp == NkLoadOp::NK_LoadOp_Clear) {
							cmd->SetClearColor(c0.clearRGBA.x, c0.clearRGBA.y, c0.clearRGBA.z, c0.clearRGBA.w);
						}
					}
					if (pass.hasDepth && pass.depth.loadOp == NkLoadOp::NK_LoadOp_Clear) {
						cmd->SetClearDepth(pass.depth.clearDepth, pass.depth.clearStencil);
					}

					// ── Choix du framebuffer ────────────────────────────────────
					// Si la passe ecrit dans des color/depth attachments transients
					// (= textures off-screen), on cree un FBO custom cache par nom.
					// Si tous les color/depth sont la swapchain (texture invalide
					// dans le GraphResource), on utilise FBO 0 (default framebuffer).
					NkFramebufferHandle fbHandle{};
					uint32 rpW = swW, rpH = swH;

					// Sur OpenGL, le swapchain (FBO 0) ne peut PAS etre attache a
					// un FBO custom. On ne cree donc un FBO custom que si AU MOINS
					// une color est une texture transiente off-screen. Sinon FBO 0
					// est utilise — qui a son propre depth, donc un depth transient
					// declare sur cette pass est ignore (cas Demo3D actuel sans HDR).
					bool needsCustomFB = false;
					for (auto &ca : pass.colors) {
						if (auto *r = FindRes(ca.resId)) {
							// FBO custom si l'attachement a une texture concrete : transient
							// (off-screen) OU import AVEC handle (redirection swapchain ->
							// offscreen editeur). La vraie swapchain a un handle null.
							if (r->texture.IsValid()) {
								needsCustomFB = true;
								if (r->transientDesc.width)
									rpW = r->transientDesc.width;
								if (r->transientDesc.height)
									rpH = r->transientDesc.height;
								break;
							}
						}
					}
					// Pass shadow-only (depth transient sans color) : FBO custom OK
					if (!needsCustomFB && pass.colors.Empty() && pass.hasDepth) {
						if (auto *r = FindRes(pass.depth.resId)) {
							if (r->isTransient && r->texture.IsValid()) {
								needsCustomFB = true;
								rpW = r->transientDesc.width;
								rpH = r->transientDesc.height;
							}
						}
					}

					if (needsCustomFB) {
						// Cache hit ?
						if (auto *cached = mFBCache.Find(pass.name)) {
							fbHandle = *cached;
						} else {
							NkFramebufferDesc fbd;
							fbd.width = rpW;
							fbd.height = rpH;
							fbd.debugName = pass.name.CStr();
							for (auto &ca : pass.colors) {
								if (auto *r = FindRes(ca.resId)) {
									if (r->texture.IsValid())
										fbd.colorAttachments.PushBack(r->texture);
								}
							}
							if (pass.hasDepth) {
								if (auto *r = FindRes(pass.depth.resId)) {
									if (r->texture.IsValid())
										fbd.depthAttachment = r->texture;
								}
							}
							fbHandle = mDevice->CreateFramebuffer(fbd);
							if (fbHandle.IsValid()) {
								mFBCache.Insert(pass.name, fbHandle);
							}
						}
					}
					// Si !needsCustomFB ou si CreateFramebuffer a echoue, fbHandle
					// reste invalide. En OpenGL, NkOpenglGetFBOID(0) retourne le
					// FBO 0 (swapchain) -> OK. En Vulkan/DX12 il n'existe pas de
					// "FBO 0" : VkFramebuffer requiert le swapchain framebuffer
					// courant. Sans ce fallback, BeginRenderPass(fb=invalid) ferme
					// immediatement (return false) -> les draws de la pass sont
					// emis HORS d'un renderPass actif -> validation error
					// VUID-vkCmdDraw-renderpass / VUID-vkCmdEndRenderPass.
					NkFramebufferHandle effectiveFb = fbHandle;
					if (!effectiveFb.IsValid()) {
						effectiveFb = mDevice->GetSwapchainFramebuffer();
					}

					// ── Choix du RenderPass ──────────────────────────────────────
					// MEME PROBLEME pour les FB transients que pour le swapchain :
					// CreateFramebuffer hardcode loadOp=CLEAR pour son implicit RP.
					// Donc une pass VFX/PostProcess qui declare loadOp=LOAD sur le
					// meme HDR transient va EFFACER le HDR via son propre FB cache
					// (l'implicit RP de ce FB a loadOp=CLEAR par defaut). Resultat :
					// Geometry rend dans HDR, puis VFX/PostProcess re-BeginRP sur le
					// meme HDR avec loadOp=CLEAR -> efface tout. Le tonemap suivant
					// sample HDR vide -> ecran gris.
					// FIX : creer un RP custom par (pass + loadOp_combo) AUSSI pour
					// les FB transients, et l'utiliser via effectiveRP. Le VkFB est
					// compatible avec tout RP de memes formats, donc on peut reutiliser
					// le FB cache avec un RP different.
					NkRenderPassHandle effectiveRP{};
					if (needsCustomFB && !pass.colors.Empty()) {
						NkString rpKey = pass.name;
						rpKey += "_T_";
						rpKey += (pass.colors[0].loadOp == NkLoadOp::NK_LoadOp_Clear) ? "C" : "L";
						if (pass.hasDepth) {
							rpKey += (pass.depth.loadOp == NkLoadOp::NK_LoadOp_Clear) ? "_DC" : "_DL";
						} else {
							rpKey += "_DX";
						}
						if (auto *cachedRP = mSwapchainRPCache.Find(rpKey)) {
							effectiveRP = *cachedRP;
						} else {
							NkRenderPassDesc rpd;
							for (auto &ca : pass.colors) {
								if (auto *r = FindRes(ca.resId)) {
									NkAttachmentDesc ad;
									ad.format = r->transientDesc.format;
									ad.samples =
										r->transientDesc.samples; // (12/11) MSAA : l'attachement garde ses echantillons
									ad.loadOp = ca.loadOp;
									ad.storeOp = NkStoreOp::NK_StoreOp_Store;
									rpd.AddColor(ad);
								}
							}
							if (pass.hasDepth) {
								if (auto *r = FindRes(pass.depth.resId)) {
									NkAttachmentDesc dad;
									dad.format = r->transientDesc.format;
									dad.samples = r->transientDesc.samples;
									dad.loadOp = pass.depth.loadOp;
									dad.storeOp = NkStoreOp::NK_StoreOp_Store;
									rpd.SetDepth(dad);
								}
							}
							effectiveRP = mDevice->CreateRenderPass(rpd);
							if (effectiveRP.IsValid())
								mSwapchainRPCache.Insert(rpKey, effectiveRP);
						}
					} else if (!needsCustomFB && !pass.colors.Empty()) {
						// Ce pass ecrit dans le swapchain. On cree un RP custom
						// compatible avec le swapchain FB (= mêmes nombre/formats
						// d'attachments, donc TOUJOURS color + depth meme si
						// pass.hasDepth=false), avec les loadOp demandes par la
						// pass et finalLayout=PRESENT pour la DERNIERE pass.
						const bool isLastSwap = (currentPassIdx == lastSwapchainPassIdx);
						NkString rpKey = pass.name;
						rpKey += "_";
						rpKey += (pass.colors[0].loadOp == NkLoadOp::NK_LoadOp_Clear) ? "C" : "L";
						if (pass.hasDepth) {
							rpKey += (pass.depth.loadOp == NkLoadOp::NK_LoadOp_Clear) ? "_DC" : "_DL";
						} else {
							rpKey += "_DX"; // depth ignored mais present
						}
						if (isLastSwap)
							rpKey += "_P"; // finalLayout=PRESENT

						if (auto *cachedRP = mSwapchainRPCache.Find(rpKey)) {
							effectiveRP = *cachedRP;
						} else {
							NkRenderPassDesc rpd;
							for (auto &ca : pass.colors) {
								NkAttachmentDesc ad;
								ad.format = mDevice->GetSwapchainFormat();
								ad.loadOp = ca.loadOp;
								ad.storeOp = NkStoreOp::NK_StoreOp_Store;
								rpd.AddColor(ad);
							}
							// Toujours ajouter un depth attachment (compat FB swapchain).
							// Si la pass ne declare pas depth, on met DONT_CARE / DONT_CARE.
							NkAttachmentDesc dad;
							dad.format = mDevice->GetSwapchainDepthFormat();
							dad.loadOp = pass.hasDepth ? pass.depth.loadOp : NkLoadOp::NK_LoadOp_Dont_Care;
							dad.storeOp = NkStoreOp::NK_StoreOp_Dont_Care;
							rpd.SetDepth(dad);
							rpd.finalForPresent = isLastSwap;
							effectiveRP = mDevice->CreateRenderPass(rpd);
							if (effectiveRP.IsValid())
								mSwapchainRPCache.Insert(rpKey, effectiveRP);
						}
					}

					NkRect2D area((int32)0, (int32)0, (int32)rpW, (int32)rpH);
					// SONDE NK_RG_ETENDUE : ce qui est REELLEMENT pose pour chaque passe -- l'etendue
					// du viewport/ciseaux (rpW x rpH), la chaine d'echange (swW x swH), et d'ou
					// vient l'etendue : la taille DECLAREE de l'attachement (transientDesc), qui pour
					// une cible IMPORTEE avec handle est le `fd` passe a ImportTexture -- pas la
					// taille reelle de la texture.
					// ⚠️ DETECTEUR DE CHANGEMENT, pas « N premieres executions » : le graphe se
					// reconstruit (SetPostConfig a la trame suivante, SetFinalColorTarget a la
					// redirection NK_CAPTURE), et une fenetre fixe melange l'avant et l'apres --
					// mesure : FXAA_Final vue a 1280x720 dans la vraie chaine d'echange alors
					// que la capture lisait la cible redirigee. On imprime a la premiere vue
					// d'une passe et a CHAQUE changement de son tuple.
					if (std::getenv("NK_RG_ETENDUE")) {
						struct Vu {
								char name[32];
								uint32 t[9];
						};

						static Vu sSeen[32];
						static uint32 sNb = 0;
						static uint32 sLines = 0;
						uint32 dw = 0, dh = 0, imp = 0, tex = 0;
						if (!pass.colors.Empty()) {
							if (auto *r = FindRes(pass.colors[0].resId)) {
								dw = r->transientDesc.width;
								dh = r->transientDesc.height;
								imp = r->isTransient ? 0u : 1u;
								tex = r->texture.IsValid() ? 1u : 0u;
							}
						}
						const uint32 t[9] = {rpW, rpH, swW, swH, needsCustomFB ? 1u : 0u, imp, tex, dw, dh};
						Vu *v = nullptr;
						for (uint32 i = 0; i < sNb; ++i)
							if (std::strncmp(sSeen[i].name, pass.name.CStr(), 31) == 0) {
								v = &sSeen[i];
								break;
							}
						bool change = false;
						if (!v && sNb < 32) {
							v = &sSeen[sNb++];
							std::strncpy(v->name, pass.name.CStr(), 31);
							v->name[31] = 0;
							change = true;
						}
						if (v && !change)
							for (int k = 0; k < 9; ++k)
								if (v->t[k] != t[k]) {
									change = true;
									break;
								}
						if (v && change && sLines < 200) {
							++sLines;
							for (int k = 0; k < 9; ++k)
								v->t[k] = t[k];
							std::printf("[rg-etendue] %-16s viewport/ciseaux %ux%u | swapchain %ux%u | fbo custom=%u"
										" | couleur0 : importee=%u handle=%u declaree %ux%u\n",
										pass.name.CStr(), rpW, rpH, swW, swH, t[4], imp, tex, dw, dh);
							std::fflush(stdout);
						}
					}
					// Si effectiveRP est invalide (cas FB custom), BeginRenderPass
					// fait fallback sur le RP associe au FB.
					cmd->BeginRenderPass(effectiveRP, effectiveFb, area);

					// Vulkan : le viewport et scissor sont en VK_DYNAMIC_STATE_*,
					// donc ils DOIVENT etre set apres BindGraphicsPipeline (sinon
					// les draws produisent du undefined behavior — souvent rien
					// a l'ecran, parfois validation error VUID-vkCmdDraw-...). On
					// les set ici en debut de pass : couvre tous les sous-systemes
					// (Render3D/PostProcess/Render2D...) sans qu'ils aient a y
					// penser. OpenGL n'a pas besoin de ce reset car son viewport
					// global persiste entre les calls.
					cmd->SetViewport(NkViewport(0.f, 0.f, (float32)rpW, (float32)rpH));
					cmd->SetScissor(area);
				}

				// 2. Callback utilisateur (les draw calls vont dans le RP courant)
				pass.execute(cmd);

				if (needsRP) {
					cmd->EndRenderPass();
				}
				// (19/12/2026) A2 : le rappel a ecrit ces ressources lui-meme et les laisse dans l'etat
				// declare ; le graphe le RETIENT (aucune barriere : c'est le rappel qui l'a posee).
				for (uint32 k = 0; k < (uint32)pass.externalWrites.Size(); ++k) {
					if (auto *r = FindRes(pass.externalWrites[k])) {
						if (sVidageImage && r->currentState != pass.externalFinal[k])
							logger.Info("[GRAPHE-VIDAGE]   etat laisse par le rappel {0} : {1} -> {2}\n", r->name,
										StateName(r->currentState), StateName(pass.externalFinal[k]));
						r->currentState = pass.externalFinal[k];
					}
				}
				if (chrono >= 0) // (18/11/2026) le chrono GPU de la passe : sa fin
					cmd->WriteTimestamp(2u * (kChronoBase + (uint32)chrono) + 1u);
			}

			return NkRResult::NK_RResult_OK;
		}

		// =====================================================================
		// Reset (libere transients, prepare pour la frame suivante)
		// =====================================================================
		void NkRenderGraph::Reset() {
			for (auto &r : mResources) {
				if (r.isTransient && r.texture.IsValid()) {
					mDevice->DestroyTexture(r.texture);
					r.texture = NkTextureHandle{};
				}
			}
			// Liberer le cache de FBO custom — ils referencaient les transients
			// qu'on vient de detruire, donc invalides desormais.
			for (auto it = mFBCache.begin(); it != mFBCache.end(); ++it) {
				if (it->Second.IsValid())
					mDevice->DestroyFramebuffer(it->Second);
			}
			mFBCache.Clear();
			// Liberer aussi les RPs custom swapchain cree par pass.
			for (auto it = mSwapchainRPCache.begin(); it != mSwapchainRPCache.end(); ++it) {
				if (it->Second.IsValid())
					mDevice->DestroyRenderPass(it->Second);
			}
			mSwapchainRPCache.Clear();
			mPasses.Clear();
			mSorted.Clear();
			mResources.Clear();
			mResByName.Clear();
			mNextResId = 1;
			mCompiled = false;
		}

		// =====================================================================
		// Debug : DOT (graphviz) et timings
		// =====================================================================
		NkString NkRenderGraph::DumpDOT() const {
			NkString out = "digraph NkRenderGraph {\n  rankdir=LR;\n  node [shape=box];\n";

			// Resources : ovales
			for (uint32 i = 0; i < (uint32)mResources.Size(); i++) {
				const auto &r = mResources[i];
				out += "  \"" + r.name + "\" [shape=oval";
				if (r.isTransient)
					out += ", style=dashed";
				out += "];\n";
			}

			// Passes
			for (uint32 pi = 0; pi < (uint32)mPasses.Size(); pi++) {
				const auto &p = mPasses[pi];
				if (!p.enabled)
					continue;
				out += "  \"" + p.name + "\" [shape=box, style=filled, fillcolor=lightblue];\n";
				for (auto rid : p.reads) {
					if (auto *r = FindRes(rid))
						out += "  \"" + r->name + "\" -> \"" + p.name + "\";\n";
				}
				for (auto &ca : p.colors) {
					if (auto *r = FindRes(ca.resId))
						out += "  \"" + p.name + "\" -> \"" + r->name + "\" [color=red];\n";
				}
				if (p.hasDepth) {
					if (auto *r = FindRes(p.depth.resId))
						out += "  \"" + p.name + "\" -> \"" + r->name + "\" [color=blue,label=depth];\n";
				}
				for (auto rid : p.storageWrites) {
					if (auto *r = FindRes(rid))
						out += "  \"" + p.name + "\" -> \"" + r->name + "\" [color=green,label=storage];\n";
				}
				// (19/12/2026) A2 : l'ecriture faite par le rappel
				for (auto rid : p.externalWrites) {
					if (auto *r = FindRes(rid))
						out += "  \"" + p.name + "\" -> \"" + r->name + "\" [color=gray,label=rappel];\n";
				}
			}

			out += "}\n";
			return out;
		}

		NkString NkRenderGraph::DumpTimings() const {
			NkString out = "=== RenderGraph Timings ===\n";
			float32 totalGpu = 0.f, totalCpu = 0.f;
			for (auto *p : mSorted) {
				char buf[160];
				nkentseu::NkSnprintf(buf, sizeof(buf), "  %-24s : GPU %.3f ms  CPU %.3f ms\n", p->name.CStr(),
									 p->gpuTimeMs, p->cpuTimeMs);
				out += buf;
				totalGpu += p->gpuTimeMs;
				totalCpu += p->cpuTimeMs;
			}
			char total[128];
			nkentseu::NkSnprintf(total, sizeof(total),
								 "  ----------------------------------------\n"
								 "  TOTAL                    : GPU %.3f ms  CPU %.3f ms\n",
								 totalGpu, totalCpu);
			out += total;
			return out;
		}

	} // namespace renderer
} // namespace nkentseu
