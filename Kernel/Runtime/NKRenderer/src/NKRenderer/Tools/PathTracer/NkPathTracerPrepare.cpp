/**
 * @file NkPathTracerPrepare.cpp
 * @brief Traceur de chemins : cache de la hiérarchie, grille des lampes et préparation de la scène.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"
#include "NKRenderer/Tools/PathTracer/NkEnergyTables.h" // (28/12/2026) l'albedo directionnel des lobes
#include "NKRenderer/Tools/PathTracer/NkZonesReglage.h" // (18/12/2026) le grain par paquets
#include "NKRenderer/Tools/PathTracer/NkMatieresProcedurales.h"
#include "NKRenderer/Materials/NkPeintureCarrosserie.h"
#include "NKImage/Core/NkImage.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkThread.h" // (24/11/2026, film-final-maison) la fin d'image en tache de fond
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"
#include "NKPlatform/NkEnv.h"
#include "NKRenderer/Core/NkRendererTypes.h" // NkLightEffectiveColor (la temperature de la balance des blancs)
#include "NKMemory/NkUtils.h"				 // (19/11/2026) NkMemCompare (NkTcSetLights)
#include "NKFileSystem/NkFile.h"			 // (23/11/2026) la BVH en cache disque
#include "NKRenderer/Tools/Denoiser/NkDenoiserSystem.h" // (24/11/2026, oidn) le debruiteur 3 : Intel OIDN derriere son pont
#include "NKRenderer/Tools/PostProcess/NkEtalonnage.h" // (02/12/2026) l'etalonnage de l'image finale (WritePng)
#include "NkPathTracerInternal.h"

namespace nkentseu {
	namespace renderer {

		using namespace pt_interne;

		namespace pt_interne {

			bool BvhCachePath(const NkTracerScene &g, usize nt, char *path, usize cap, uint64 *fingerprint) {
				const char *folder = env::GetEnvVar("NK_TRACEUR_CACHE_BVH");
				if (!folder || !folder[0])
					return false;
				*fingerprint = BvhFingerprint(g, nt);
				NkSnprintf(path, cap, "%s/bvh_%016llx_%llu.bin", folder, (unsigned long long)*fingerprint,
						   (unsigned long long)nt);
				return true;
			}

			bool ReadBvhCache(NkTracerScene &g, usize nt) {
				char path[600];
				uint64 fingerprint = 0;
				const NkElapsedTime t0 = NkChrono::Now();
				if (!BvhCachePath(g, nt, path, sizeof(path), &fingerprint))
					return false;
				const NkVector<nk_uint8> o = NkFile::ReadAllBytes(path);
				if (o.Empty()) {
					NkPrintfOutput("[traceur] BVH : pas de cache (%s) -- construite\n", path);
					return false;
				}
				uint32 en[4] = {0u, 0u, 0u, 0u};
				uint64 h = 0;
				const usize head = sizeof(en) + sizeof(h);
				if (o.Size() < head) {
					NkPrintfOutput("[traceur] BVH : cache REFUSE (trop court) -- reconstruite\n");
					return false;
				}
				memory::NkMemCopy(en, o.Data(), sizeof(en));
				memory::NkMemCopy(&h, o.Data() + sizeof(en), sizeof(h));
				const usize nn = (usize)en[3];
				if (en[0] != kBvhMagique || en[1] != kBvhVersion || (usize)en[2] != nt || h != fingerprint ||
					nn == 0u || o.Size() != head + nt * sizeof(uint32) + nn * sizeof(NkTracerNode)) {
					NkPrintfOutput("[traceur] BVH : cache REFUSE (en-tete ou taille) -- reconstruite\n");
					return false;
				}
				g.order.Resize(nt);
				g.nodes.Resize(nn);
				memory::NkMemCopy(g.order.Data(), o.Data() + head, nt * sizeof(uint32));
				memory::NkMemCopy(g.nodes.Data(), o.Data() + head + nt * sizeof(uint32), nn * sizeof(NkTracerNode));
				if (env::GetEnvVar("NK_TRACEUR_CACHE_BVH_MUTATION") && nt > 1u)
					g.order[1] = g.order[0]; // la contre-epreuve : plus une permutation
				// la verification : `ordre` est une permutation, chaque noeud reste dans ses bornes
				bool ok = true;
				{
					NkVector<uint8> vu;
					vu.Resize(nt);
					for (usize i = 0; i < nt; ++i)
						vu[i] = 0u;
					for (usize i = 0; i < nt && ok; ++i) {
						const uint32 k = g.order[i];
						if ((usize)k >= nt || vu[k])
							ok = false;
						else
							vu[k] = 1u;
					}
					for (usize i = 0; i < nn && ok; ++i) {
						const NkTracerNode &n = g.nodes[i];
						if (n.nb > 0)
							ok = n.g >= 0 && (usize)n.g + (usize)n.nb <= nt;
						else
							ok = n.nb == 0 && n.g > 0 && (usize)n.g + 1u < nn;
					}
				}
				if (!ok) {
					g.order.Resize(nt);
					for (usize i = 0; i < nt; ++i)
						g.order[i] = (uint32)i;
					g.nodes.Clear();
					NkPrintfOutput("[traceur] BVH : cache REFUSE (ordre ou noeuds hors bornes) -- reconstruite\n");
					return false;
				}
				NkPrintfOutput("[traceur] BVH : RELUE du cache en %.0f ms (%llu noeuds) : %s\n",
							   (NkChrono::Now() - t0).ToMilliseconds(), (unsigned long long)nn, path);
				return true;
			}

			void WriteBvhCache(const NkTracerScene &g, usize nt) {
				char path[600];
				uint64 fingerprint = 0;
				if (!BvhCachePath(g, nt, path, sizeof(path), &fingerprint))
					return;
				const usize nn = g.nodes.Size();
				const uint32 en[4] = {kBvhMagique, kBvhVersion, (uint32)nt, (uint32)nn};
				const usize head = sizeof(en) + sizeof(fingerprint);
				NkVector<nk_uint8> o;
				o.Resize(head + nt * sizeof(uint32) + nn * sizeof(NkTracerNode));
				memory::NkMemCopy(o.Data(), en, sizeof(en));
				memory::NkMemCopy(o.Data() + sizeof(en), &fingerprint, sizeof(fingerprint));
				memory::NkMemCopy(o.Data() + head, g.order.Data(), nt * sizeof(uint32));
				memory::NkMemCopy(o.Data() + head + nt * sizeof(uint32), g.nodes.Data(), nn * sizeof(NkTracerNode));
				const bool ok = NkFile::WriteAllBytes(path, o);
				NkPrintfOutput("[traceur] BVH : cache %s (%.0f Mo) : %s\n", ok ? "ecrit" : "NON ecrit",
							   (float64)o.Size() / 1048576.0, path);
			}

			// (04/12/2026) LA CASE de la grille des lampes ou tombe p ; -1 hors de la grille (ou sans grille)
			int32 GridCell(const NkTracerScene &g, NkTracerV3 p) {
				if (!g.grid)
					return -1;
				const float32 inv = 1.f / g.grCase;
				const float32 fx = (p.x - g.grMin[0]) * inv, fy = (p.y - g.grMin[1]) * inv,
							  fz = (p.z - g.grMin[2]) * inv;
				if (fx < 0.f || fy < 0.f || fz < 0.f)
					return -1;
				const int32 ix = (int32)fx, iy = (int32)fy, iz = (int32)fz;
				if (ix >= g.grN[0] || iy >= g.grN[1] || iz >= g.grN[2])
					return -1;
				return (iz * g.grN[1] + iy) * g.grN[0] + ix;
			}

			// (04/12/2026) la probabilite de la lampe `i` dans la liste de la case `c` (0 : absente)
			float32 QCase(const NkTracerScene &g, int32 c, int32 i) {
				const int32 *id = g.grIdx.Data() + (usize)c * (usize)kGrK;
				const float32 *cd = g.grCdf.Data() + (usize)c * (usize)kGrK;
				float32 before = 0.f;
				for (int32 j = 0; j < kGrK && id[j] >= 0; ++j) {
					if (id[j] == i)
						return cd[j] - before;
					before = cd[j];
				}
				return 0.f;
			}

			// (04/12/2026, film de la visite) LA GRILLE DES LAMPES. Le defaut mesure : dans les pieces de la
			// maison (330 sources de jour, 68 700 lm), les candidates RIS sont tirees selon la PUISSANCE de toute la
			// maison ; les lampes d'une petite piece en pesent ~1 % : elles sont rarement candidates, et la cible RIS
			// (sans visibilite) choisit souvent une lampe d'une autre piece, dont le rayon d'ombre est bloque. Mur du
			// dressing a 64 ech. : ecart type relatif par pixel 1,69, mediane |relatif| 0,91 ; OIDN en fait des taches
			// (« aquarelle », Rodolf). ICI : une grille de cases (NK_TRACEUR_GRILLE_LAMPES=<cote, m>) sur la boite des
			// sources (+3 m) ; pour chaque case, les 48 lampes de plus forte puissance / d2 au centre, leur VISIBILITE
			// mesuree depuis 5 points de la case (rayons d'ombre vers le centre de la lampe), et les kGrK meilleures
			// selon puissance / d2 x visibilite. Sans la variable : g.grille = false, aucune case, le tirage d'avant au
			// bit pres.
			void LightGrid(NkTracerScene &g) {
				g.grid = false;
				g.grIdx.Clear();
				g.grCdf.Clear();
				const char *v = env::GetEnvVar("NK_TRACEUR_GRILLE_LAMPES");
				if (!v || !v[0] || (v[0] == '0' && v[1] == 0))
					return;
				// le cote d'une case (m) : chiffres et point decimal
				float32 side = 0.f, frac = 0.f;
				bool point = false;
				for (int32 k = 0; v[k]; ++k) {
					if (v[k] == '.' || v[k] == ',')
						point = true;
					else if (v[k] >= '0' && v[k] <= '9') {
						if (point) {
							frac = frac == 0.f ? 0.1f : frac * 0.1f;
							side += (float32)(v[k] - '0') * frac;
						} else
							side = side * 10.f + (float32)(v[k] - '0');
					}
				}
				const usize ns = g.s.sources.Size();
				if (side <= 0.f || ns == 0 || g.totalPower <= 0.f)
					return;
				const NkElapsedTime t0 = NkChrono::Now();
				float32 mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f};
				for (usize i = 0; i < ns; ++i)
					for (int32 a = 0; a < 3; ++a) {
						mn[a] = Min(mn[a], g.s.sources[i].p[a] - 3.f);
						mx[a] = Max(mx[a], g.s.sources[i].p[a] + 3.f);
					}
				// au plus 200 000 cases : le cote grandit si la boite est trop grande
				for (;;) {
					usize n = 1;
					for (int32 a = 0; a < 3; ++a)
						n *= (usize)((mx[a] - mn[a]) / side) + 1u;
					if (n <= 200000u)
						break;
					side *= 1.25f;
				}
				for (int32 a = 0; a < 3; ++a) {
					g.grMin[a] = mn[a];
					g.grN[a] = (int32)((mx[a] - mn[a]) / side) + 1;
				}
				g.grCase = side;
				const usize nc = (usize)g.grN[0] * (usize)g.grN[1] * (usize)g.grN[2];
				g.grIdx.Resize(nc * (usize)kGrK);
				g.grCdf.Resize(nc * (usize)kGrK);
				g.gridMutation = env::GetEnvVar("NK_TRACEUR_GRILLE_LAMPES_MUTATION") != nullptr;
				const NkScSource *SRC = g.s.sources.Data();
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				auto oneCell = [&](nk_size c) {
					constexpr int32 kT = 48;
					const int32 ix = (int32)(c % (usize)g.grN[0]);
					const int32 iy = (int32)((c / (usize)g.grN[0]) % (usize)g.grN[1]);
					const int32 iz = (int32)(c / ((usize)g.grN[0] * (usize)g.grN[1]));
					const NkTracerV3 ctr =
						Mk(g.grMin[0] + ((float32)ix + 0.5f) * side, g.grMin[1] + ((float32)iy + 0.5f) * side,
						   g.grMin[2] + ((float32)iz + 0.5f) * side);
					// 1. les kT lampes de plus forte puissance / d2 au centre
					int32 id[kT];
					float32 e[kT];
					int32 n = 0;
					for (usize i = 0; i < ns; ++i) {
						const NkTracerV3 dv = Mk(SRC[i].p[0], SRC[i].p[1], SRC[i].p[2]) - ctr;
						const float32 ei = Max(0.f, SRC[i].puissance) / Max(Dot(dv, dv), 0.25f);
						if (ei <= 0.f)
							continue;
						if (n < kT) {
							id[n] = (int32)i;
							e[n] = ei;
							++n;
						} else {
							int32 m = 0;
							for (int32 k = 1; k < kT; ++k)
								if (e[k] < e[m])
									m = k;
							if (ei > e[m]) {
								id[m] = (int32)i;
								e[m] = ei;
							}
						}
					}
					// 2. leur visibilite depuis 5 points de la case (le centre et un tetraedre a 0,3 cote)
					const float32 h = 0.3f * side;
					const NkTracerV3 pts[5] = {ctr, ctr + Mk(h, h, h), ctr + Mk(h, -h, -h), ctr + Mk(-h, h, -h),
									   ctr + Mk(-h, -h, h)};
					for (int32 k = 0; k < n; ++k) {
						const NkScSource &q = SRC[id[k]];
						const NkTracerV3 pl = Mk(q.p[0], q.p[1], q.p[2]);
						float32 vis = 0.f;
						for (int32 j = 0; j < 5; ++j) {
							const NkTracerV3 dv = pl - pts[j];
							const float32 dl = Root(Max(Dot(dv, dv), 1e-8f));
							const float32 tmax = dl - q.radius - 2e-3f;
							if (tmax <= 0.f) {
								vis += 1.f;
								continue;
							}
							const NkTracerV3 tr = Transmission(g, pts[j], dv * (1.f / dl), tmax);
							vis += (tr.x + tr.y + tr.z) * (1.f / 3.f);
						}
						e[k] *= vis * 0.2f;
					}
					// 3. les kGrK meilleures (tri par selection), cumul normalise
					int32 *oi = g.grIdx.Data() + (usize)c * (usize)kGrK;
					float32 *oc = g.grCdf.Data() + (usize)c * (usize)kGrK;
					float32 sum = 0.f;
					int32 taken = 0;
					for (; taken < kGrK; ++taken) {
						int32 m = -1;
						for (int32 k = 0; k < n; ++k)
							if (e[k] > 0.f && (m < 0 || e[k] > e[m]))
								m = k;
						if (m < 0)
							break;
						oi[taken] = id[m];
						sum += e[m];
						oc[taken] = sum;
						e[m] = 0.f;
					}
					for (int32 k = 0; k < taken; ++k)
						oc[k] = k == taken - 1 ? 1.f : oc[k] / sum;
					for (int32 k = taken; k < kGrK; ++k) {
						oi[k] = -1;
						oc[k] = 2.f;
					}
				};
				pool.ParallelFor((nk_size)nc, oneCell, (nk_size)64);
				pool.Join();
				g.grid = true; // apres la mesure : GridCell ne sert qu'aux rendus
				usize pleines = 0;
				for (usize c = 0; c < nc; ++c)
					if (g.grIdx[c * (usize)kGrK] >= 0)
						++pleines;
				NkPrintfOutput("[traceur] GRILLE DES LAMPES : %d x %d x %d cases de %.2f m (%llu eclairees sur %llu), "
							   "%d lampes par case, "
							   "%.0f %% des candidates dans la case%s, %.0f ms\n",
							   (int)g.grN[0], (int)g.grN[1], (int)g.grN[2], (float64)side, (unsigned long long)pleines,
							   (unsigned long long)nc, (int)kGrK, (float64)(g.grAlpha * 100.f),
							   g.gridMutation ? " -- MUTATION : poids sans le melange" : "",
							   (NkChrono::Now() - t0).ToMilliseconds());
			}

			bool PrepareInternal(NkTracerScene &g, const char *mapsFolder) {
				Hist().valid = false; // (17/11) une autre scene : l'historique du debruitage temporel tombe
				g.isReady = false;
				g.tris.Clear();
				g.nodes.Clear();
				g.order.Clear();
				for (int32 i = 0; i < 256; ++i) {
					const float32 c = (float32)i / 255.f;
					g.lin[i] = c <= 0.04045f ? c / 12.92f : (float32)math::NkPow((float64)((c + 0.055f) / 1.055f), 2.4);
				}
				const usize nt = g.s.sorting.Size() / 3;
				g.tris.Resize(nt);
				g.order.Resize(nt);
				const float32 *P = g.s.P.Data();
				for (usize i = 0; i < nt; ++i) {
					NkTriangle t;
					t.i0 = g.s.sorting[i * 3];
					t.i1 = g.s.sorting[i * 3 + 1];
					t.i2 = g.s.sorting[i * 3 + 2];
					t.v0 = Mk(P[t.i0 * 3], P[t.i0 * 3 + 1], P[t.i0 * 3 + 2]);
					t.e1 = Mk(P[t.i1 * 3], P[t.i1 * 3 + 1], P[t.i1 * 3 + 2]) - t.v0;
					t.e2 = Mk(P[t.i2 * 3], P[t.i2 * 3 + 1], P[t.i2 * 3 + 2]) - t.v0;
					t.mat = g.s.triMat[i];
					g.tris[i] = t;
					g.order[i] = (uint32)i;
				}
				if (nt > 0 && !ReadBvhCache(g, nt)) // (23/11/2026) la BVH en cache disque (NK_TRACEUR_CACHE_BVH)
				{
					g.nodes.PushBack(NkTracerNode{});
					Build(g, 0, 0, (int32)nt, 0);
					WriteBvhCache(g, nt);
				}
				// cartes de couleur (classes employees)
				for (int32 c = 0; c < NK_MaterialClass_Count; ++c) {
					g.maps[c].w = 0;
					bool sert = false;
					for (usize m = 0; m < g.s.mats.Size(); ++m)
						if (g.s.mats[m].className == c)
							sert = true;
					if (!sert || !mapsFolder || !NkMatiereDe(c).maps)
						continue;
					char ch[600];
					NkMaterialPath(c, mapsFolder, 0, ch, 600);
					NkImage im;
					if (!im.Load(ch, 4) || im.Width() <= 0)
						continue;
					NkTracerMap &k = g.maps[c];
					k.w = im.Width();
					k.h = im.Height();
					k.rgb.Resize((usize)k.w * (usize)k.h * 3);
					float64 s[3] = {0.0, 0.0, 0.0};
					for (int32 y = 0; y < k.h; ++y) {
						const uint8 *ln = im.RowPtr(y);
						for (int32 x = 0; x < k.w; ++x)
							for (int32 a = 0; a < 3; ++a) {
								const uint8 v = ln[x * 4 + a];
								k.rgb[((usize)y * (usize)k.w + (usize)x) * 3 + (usize)a] = v;
								s[a] += g.lin[v];
							}
					}
					for (int32 a = 0; a < 3; ++a)
						k.moy[a] = Max(0.02f, (float32)(s[a] / ((float64)k.w * (float64)k.h)));
				}
				// (11/11/2026) LES CARTES D'OBJET (feuilles detourees, ecorce), une fois par chemin
				g.cobj.Clear();
				g.mapOf.Resize(g.s.mats.Size());
				g.normalOf.Resize(g.s.mats.Size());
				{
					int32 readValues = 0, illisibles = 0;
					// une carte par CLE (le chemin ; « couleur|orm » pour une photo), chargee une fois ; -1 :
					// illisible. `orm` : la rugosite (son vert) passe dans l'alpha (13/11, les photos CC0)
					auto load = [&](const char *ch, const char *orm, float32 scale, const char *what) -> int32 {
						char key[600];
						NkSnprintf(key, sizeof(key), "%s%s%s@%.4f", ch, orm ? "|" : "", orm ? orm : "", (double)scale);
						for (usize k = 0; k < g.cobj.Size(); ++k) {
							const char *a = g.cobj[k].path;
							const char *b = key;
							while (*a && *a == *b) {
								++a;
								++b;
							}
							if (*a == 0 && *b == 0)
								return (int32)k;
						}
						NkImage im, io;
						if (!im.Load(ch, 4) || im.Width() <= 0 || im.Height() <= 0 ||
							(orm && (!io.Load(orm, 4) || io.Width() != im.Width() || io.Height() != im.Height()))) {
							++illisibles;
							NkPrintfOutput("[traceur] carte d'objet ILLISIBLE (la matiere %s reste unie) : %s%s%s\n",
										   what, ch, orm ? " / " : "", orm ? orm : "");
							return -1;
						}
						NkObjectMap co;
						co.w = im.Width();
						co.h = im.Height();
						co.rugA = orm != nullptr;
						co.scale = scale;
						NkSnprintf(co.path, sizeof(co.path), "%s", key);
						co.rgba.Resize((usize)co.w * (usize)co.h * 4u);
						for (int32 y = 0; y < co.h; ++y) {
							const uint8 *ln = im.RowPtr(y);
							const uint8 *lo = orm ? io.RowPtr(y) : nullptr;
							for (int32 x = 0; x < co.w * 4; ++x)
								co.rgba[(usize)y * (usize)co.w * 4u + (usize)x] =
									(lo && (x & 3) == 3) ? lo[x - 2] : ln[x];
						}
						g.cobj.PushBack(co);
						++readValues;
						return (int32)g.cobj.Size() - 1;
					};
					for (usize m = 0; m < g.s.mats.Size(); ++m) {
						const NkScMateriau &M = g.s.mats[m];
						const float32 ech = M.scaleMap > 0.f ? M.scaleMap : 0.f;
						g.mapOf[m] = M.map[0]
										 ? load(M.map, (M.ormMap[0] && ech > 0.f) ? M.ormMap : nullptr, ech, M.name)
										 : -1;
						g.normalOf[m] = (M.normalMap[0] && ech > 0.f) ? load(M.normalMap, nullptr, ech, M.name) : -1;
					}
					if (readValues || illisibles)
						NkPrintfOutput("[traceur] cartes d'objet : %d lue(s), %d illisible(s)\n", (int)readValues,
									   (int)illisibles);
				}
				// sources : repartition selon la puissance
				g.cdfSources.Resize(g.s.sources.Size());
				g.totalPower = 0.f;
				for (usize i = 0; i < g.s.sources.Size(); ++i) {
					g.totalPower += Max(0.f, g.s.sources[i].puissance);
					g.cdfSources[i] = g.totalPower;
				}
				// (04/12/2026) la grille des lampes (NK_TRACEUR_GRILLE_LAMPES ; sans elle : rien)
				if (nt > 0)
					LightGrid(g);
				g.isReady = nt > 0;
				return g.isReady;
			}
		} // namespace pt_interne

	} // namespace renderer
} // namespace nkentseu
