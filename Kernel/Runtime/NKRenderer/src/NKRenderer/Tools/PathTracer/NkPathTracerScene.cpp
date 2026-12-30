/**
 * @file NkPathTracerScene.cpp
 * @brief Traceur de chemins : hiérarchie de volumes englobants, rayons et surfaces.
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

			NkTracerScene &G() {
				static NkTracerScene g;
				return g;
			}

			uint64 gNonFinis = 0; // echantillons ecartes (NaN, infini) depuis le dernier rendu
			// compteurs de traversee (par fil) : noeuds visites, triangles testes
			thread_local uint64 tNodes = 0, tTris = 0;
			uint64 gNodes = 0, gTriangles = 0;

			void TriangleBox(const NkTriangle &t, NkTracerBox &b) {
				const float32 a[3] = {t.v0.x, t.v0.y, t.v0.z};
				const float32 p1[3] = {t.v0.x + t.e1.x, t.v0.y + t.e1.y, t.v0.z + t.e1.z};
				const float32 p2[3] = {t.v0.x + t.e2.x, t.v0.y + t.e2.y, t.v0.z + t.e2.z};
				b.Added(a);
				b.Added(p1);
				b.Added(p2);
			}

			float32 Center(const NkTriangle &t, int32 a) {
				const float32 v0 = a == 0 ? t.v0.x : (a == 1 ? t.v0.y : t.v0.z);
				const float32 e1 = a == 0 ? t.e1.x : (a == 1 ? t.e1.y : t.e1.z);
				const float32 e2 = a == 0 ? t.e2.x : (a == 1 ? t.e2.y : t.e2.z);
				return v0 + (e1 + e2) * (1.f / 3.f);
			}

			// remplit le noeud `ni` (deja alloue) ; les deux enfants sont alloues COTE A COTE
			// avant de descendre (la traversee lit le droit en g + 1)
			void Build(NkTracerScene &g, int32 ni, int32 begin, int32 end, int32 prof) {
				NkTracerBox b, bc;
				for (int32 i = begin; i < end; ++i) {
					TriangleBox(g.tris[g.order[(usize)i]], b);
					float32 c[3];
					for (int32 a = 0; a < 3; ++a)
						c[a] = Center(g.tris[g.order[(usize)i]], a);
					bc.Added(c);
				}
				NkTracerNode nd;
				for (int32 a = 0; a < 3; ++a) {
					nd.mn[a] = b.mn[a];
					nd.mx[a] = b.mx[a];
				}
				const int32 n = end - begin;
				if (n <= 4 || prof > 60) {
					nd.g = begin;
					nd.nb = n;
					g.nodes[(usize)ni] = nd;
					return;
				}
				// la meilleure coupe : 3 axes x 12 casiers, cout = aire x nombre
				const int32 kC = 12;
				float32 best = 1e30f;
				int32 axis = -1, cut = 0;
				for (int32 a = 0; a < 3; ++a) {
					const float32 lo = bc.mn[a], hi = bc.mx[a];
					if (hi - lo < 1e-6f)
						continue;
					NkTracerBox bb[kC];
					int32 cnt[kC] = {0};
					for (int32 i = begin; i < end; ++i) {
						const NkTriangle &t = g.tris[g.order[(usize)i]];
						int32 k = (int32)((Center(t, a) - lo) / (hi - lo) * (float32)kC);
						k = k < 0 ? 0 : (k >= kC ? kC - 1 : k);
						++cnt[k];
						TriangleBox(t, bb[k]);
					}
					for (int32 c = 1; c < kC; ++c) {
						NkTracerBox l, r;
						int32 nl = 0, nr = 0;
						for (int32 k = 0; k < c; ++k) {
							if (cnt[k]) {
								l.Added(bb[k]);
								nl += cnt[k];
							}
						}
						for (int32 k = c; k < kC; ++k) {
							if (cnt[k]) {
								r.Added(bb[k]);
								nr += cnt[k];
							}
						}
						if (nl == 0 || nr == 0)
							continue;
						const float32 cout = l.Area() * (float32)nl + r.Area() * (float32)nr;
						if (cout < best) {
							best = cout;
							axis = a;
							cut = c;
						}
					}
				}
				int32 middle = (begin + end) / 2;
				if (axis >= 0 && best < b.Area() * (float32)n) {
					const float32 lo = bc.mn[axis], hi = bc.mx[axis];
					int32 i = begin, j = end - 1;
					while (i <= j) {
						int32 k = (int32)((Center(g.tris[g.order[(usize)i]], axis) - lo) / (hi - lo) * (float32)kC);
						k = k < 0 ? 0 : (k >= kC ? kC - 1 : k);
						if (k < cut)
							++i;
						else {
							const uint32 tmp = g.order[(usize)i];
							g.order[(usize)i] = g.order[(usize)j];
							g.order[(usize)j] = tmp;
							--j;
						}
					}
					middle = i;
					if (middle == begin || middle == end)
						middle = (begin + end) / 2;
				} else if (n <= 12) {
					nd.g = begin;
					nd.nb = n;
					g.nodes[(usize)ni] = nd;
					return;
				}
				const int32 left = (int32)g.nodes.Size();
				g.nodes.PushBack(NkTracerNode{});
				g.nodes.PushBack(NkTracerNode{});
				nd.g = left;
				nd.nb = 0;
				g.nodes[(usize)ni] = nd;
				Build(g, left, begin, middle, prof + 1);
				Build(g, left + 1, middle, end, prof + 1);
			}

			NkMiddle gMiddle;

			NkTracerV3 Inv(NkTracerV3 d) {
				return NkTracerV3{1.f / (Abs(d.x) > 1e-12f ? d.x : 1e-12f), 1.f / (Abs(d.y) > 1e-12f ? d.y : 1e-12f),
						  1.f / (Abs(d.z) > 1e-12f ? d.z : 1e-12f)};
			}

			bool Tracer(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 d, float32 tmax, NkImpact &h) {
				if (g.nodes.Empty())
					return false;
				const NkTracerV3 inv = Inv(d);
				// pointeurs nus : operator[] de NkVector garde une assertion (la traversee en paie des millions)
				const NkTracerNode *NO = g.nodes.Data();
				const uint32 *OR = g.order.Data();
				const NkTriangle *TR = g.tris.Data();
				int32 stack[96];
				int32 np = 0;
				stack[np++] = 0;
				h.t = tmax;
				h.sorting = -1;
				while (np > 0) {
					const NkTracerNode &n = NO[stack[--np]];
					++tNodes;
					float32 te;
					if (!RayBox(n, o, inv, h.t, te))
						continue;
					if (n.nb > 0) {
						for (int32 i = 0; i < n.nb; ++i) {
							const uint32 ti = OR[n.g + i];
							float32 tt, u, v;
							++tTris;
							if (MT(TR[ti], o, d, 1e-4f, h.t, tt, u, v)) {
								if (!AlphaPasse(g, TR[ti], u, v))
									continue; // (11/11) un texel detoure : le rayon passe
								h.t = tt;
								h.b1 = u;
								h.b2 = v;
								h.sorting = (int32)ti;
							}
						}
					} else if (np < 94) {
						float32 ta, tb;
						const bool ha = RayBox(NO[n.g], o, inv, h.t, ta);
						const bool hb = RayBox(NO[n.g + 1], o, inv, h.t, tb);
						if (ha && hb) {
							if (ta < tb) {
								stack[np++] = n.g + 1;
								stack[np++] = n.g;
							} else {
								stack[np++] = n.g;
								stack[np++] = n.g + 1;
							}
						} else if (ha)
							stack[np++] = n.g;
						else if (hb)
							stack[np++] = n.g + 1;
					}
				}
				return h.sorting >= 0;
			}

			// (03/12/2026) LA CONTRE-EPREUVE du banc de l'absorption, lue une fois : NK_ABSORPTION_MUTATION=1
			// retourne l'entree et la sortie (le milieu pose du MAUVAIS cote de la surface, au chemin et aux rayons
			// d'ombre) ; sans la variable : faux. Le nuanceur fait de meme (NK_ABSORPTION_MUTATION defini par
			// NkTracerGPU.cpp).
			bool MutationAbsorption() {
				static const bool m = env::GetEnvVar("NK_ABSORPTION_MUTATION") != nullptr;
				return m;
			}

			// (05/12/2026) LE BANC DE LA VITRE SEUL (NkTcGlassBench) : vrai, le soleil n'est plus tire par la
			// lumiere directe et le chemin le compte quand un rebond tombe dans son disque, apres tout rebond
			// (l'estimateur du seul rebond, sans rayon d'ombre : la reference de la regle du compte). Faux hors du banc
			// : rien ne change.
			bool gBenchDiskOnly = false;

			// (13/11) LES CONTRE-EPREUVES des bancs du milieu (processeur), lues une fois : NK_MILIEU_MUTATION=1 -> 1,
			// les rayons d'ombre ignorent le milieu ; =phase -> 2, la phase est retournee (evaluee et tiree avec -g) ;
			// =suite -> 3, le chemin s'arrete a la premiere diffusion (diffusion simple seulement). Sans la variable :
			// 0.
			int32 MiddleMutation() {
				static const int32 m = [] {
					const char *v = env::GetEnvVar("NK_MILIEU_MUTATION");
					if (!v)
						return 0;
					if (v[0] == 'p')
						return 2;
					if (v[0] == 's')
						return 3;
					return 1;
				}();
				return m;
			}

			// le parametre g de la phase, tel que le chemin l'emploie (retourne par la contre-epreuve « phase »)
			float32 GMiddle() {
				return MiddleMutation() == 2 ? -gMiddle.g : gMiddle.g;
			}

			// (13/11) la transmission d'un rayon d'ombre : les surfaces (vitres, feuilles) x le milieu participant
			// (03/12/2026) `sig0` : voir TransmissionSurfaces (nul : le calcul d'avant)
			NkTracerV3 Transmission(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 d, float32 tmax, const NkTracerV3 *sig0) {
				const NkTracerV3 ts = TransmissionSurfaces(g, o, d, tmax, sig0);
				const bool mutation = MiddleMutation() == 1;
				if (!gMiddle.active || mutation || (ts.x <= 0.f && ts.y <= 0.f && ts.z <= 0.f))
					return ts;
				return ts * TrMedium(o, d, tmax);
			}

			NkTracerV3 TransmissionSurfaces(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 d, float32 tmax, const NkTracerV3 *sig0) {
				NkTracerV3 tr{1.f, 1.f, 1.f};
				// (03/12/2026) LE VOLUME TRAVERSE, sans tri des impacts (le parcours de la BVH n'est pas
				// ordonne) : la profondeur optique tau = tmax x sigmaFin + somme(sorties) sigma t - somme(entrees)
				// sigma t, sigmaFin = sig0 + somme(entrees) sigma - somme(sorties) sigma (le milieu au bout du
				// segment). Parti dans l'eau et sorti a t : tau = sigma t ; entre a t vers une lampe noyee : sigma
				// (tmax - t).
				const bool vol = sig0 != nullptr;
				NkTracerV3 sE{0.f, 0.f, 0.f}, sX{0.f, 0.f, 0.f}, tE{0.f, 0.f, 0.f}, tX{0.f, 0.f, 0.f};
				bool absorbant = vol && (sig0->x > 0.f || sig0->y > 0.f || sig0->z > 0.f);
				const NkTracerV3 inv = Inv(d);
				const NkTracerNode *NO = g.nodes.Data();
				const uint32 *OR = g.order.Data();
				const NkTriangle *TR = g.tris.Data();
				const NkScMateriau *MA = g.s.mats.Data();
				int32 stack[96];
				int32 np = 0;
				stack[np++] = 0;
				while (np > 0) {
					const NkTracerNode &n = NO[stack[--np]];
					++tNodes;
					float32 te;
					if (!RayBox(n, o, inv, tmax, te))
						continue;
					if (n.nb > 0) {
						for (int32 i = 0; i < n.nb; ++i) {
							const NkTriangle &t = TR[OR[n.g + i]];
							float32 tt, u, v;
							++tTris;
							if (!MT(t, o, d, 1e-4f, tmax, tt, u, v))
								continue;
							if (!AlphaPasse(g, t, u, v))
								continue; // (11/11) l'ombre d'une feuille detouree suit son contour
							const NkScMateriau &m = MA[t.mat];
							if (m.transmission > 0.5f) {
								tr = Mul(tr, Mk(m.color[0], m.color[1], m.color[2]) * 0.96f);
								if (Luminance(tr) < 1e-3f)
									return NkTracerV3{0.f, 0.f, 0.f};
								// (03/12/2026) un dielectrique absorbant : entree ou sortie, lue sur la normale
								// geometrique tournee du cote de la normale lissee (comme Surf)
								if (vol && (m.absorption[0] > 0.f || m.absorption[1] > 0.f || m.absorption[2] > 0.f)) {
									const float32 *N = g.s.N.Data();
									const float32 w0 = 1.f - u - v;
									const NkTracerV3 nl = Mk(N[t.i0 * 3] * w0 + N[t.i1 * 3] * u + N[t.i2 * 3] * v,
													 N[t.i0 * 3 + 1] * w0 + N[t.i1 * 3 + 1] * u + N[t.i2 * 3 + 1] * v,
													 N[t.i0 * 3 + 2] * w0 + N[t.i1 * 3 + 2] * u + N[t.i2 * 3 + 2] * v);
									NkTracerV3 ng = Cross(t.e1, t.e2);
									if (Dot(ng, nl) < 0.f)
										ng = ng * -1.f;
									const NkTracerV3 s = Mk(m.absorption[0], m.absorption[1], m.absorption[2]);
									if ((Dot(d, ng) < 0.f) != MutationAbsorption()) { // (la contre-epreuve : retourne)
										sE = sE + s;
										tE = tE + s * tt;
									} else {
										sX = sX + s;
										tX = tX + s * tt;
									}
									absorbant = true;
								}
							} else
								return NkTracerV3{0.f, 0.f, 0.f};
						}
					} else if (np < 94) {
						stack[np++] = n.g;
						stack[np++] = n.g + 1;
					}
				}
				if (absorbant) {
					const NkTracerV3 end = *sig0 + sE - sX;
					const NkTracerV3 tau = Mk(Max(0.f, end.x), Max(0.f, end.y), Max(0.f, end.z)) * tmax + tX - tE;
					tr = Mul(tr, Absorbee(Mk(Max(0.f, tau.x), Max(0.f, tau.y), Max(0.f, tau.z)), 1.f));
				}
				return tr;
			}
		} // namespace pt_interne

	} // namespace renderer
} // namespace nkentseu
