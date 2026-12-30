/**
 * @file NkPathTracerPack.cpp
 * @brief Traceur de chemins : portails de lumière et emballage de la scène pour la carte graphique.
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

		// Définie avec le rendu par le processeur (NkPathTracerCore.cpp).
		bool Finaliser(const NkTcCamera &cam, const NkTcSettings &r, const char *png, const NkBuffers &tb,
					   float64 msRender, uint64 rays, const char *materiel, NkTcStats *stats);

		// (20/11/2026) LES PORTAILS DE LUMIERE (l'idee publiee de Corona et de Cycles ; aucune ligne de
		// leur code) : les vitres de la scene preparee deviennent des RECTANGLES par lesquels le nuanceur tire le ciel
		// (traceur_chemins.comp.nksl, NK_PORTAILS). Les triangles de vitre (transmission > 0,5) se groupent par
		// composante connexe (sommets confondus au millimetre) et par plan (normale a 18 degres, 2 cm) ; chaque groupe
		// donne son rectangle englobant dans son plan (U horizontal, V selon la pente) ; les couches d'un meme vitrage
		// (double vitrage : quatre faces) n'en gardent qu'une (la plus grande) ; un rectangle n'est un PORTAIL que s'il
		// s'ouvre sur le dehors d'un seul cote (32 rayons par face : au moins 15 % s'echappent vers le ciel d'un cote,
		// au plus la moitie de cela de l'autre) -- le verre d'un meuble, enferme, n'en est pas un. 128 portails au plus
		// (les plus grands).

		namespace pt_interne {

			int32 FindRoot(NkVector<int32> &parent, int32 a) {
				while (parent[(usize)a] != a) {
					parent[(usize)a] = parent[(usize)parent[(usize)a]];
					a = parent[(usize)a];
				}
				return a;
			}

			void AxesPortail(NkTracerV3 n, NkTracerV3 &U, NkTracerV3 &V) {
				U = Abs(n.y) < 0.9f ? Norm(Cross(n, Mk(0.f, 1.f, 0.f))) : Norm(Cross(n, Mk(1.f, 0.f, 0.f)));
				V = Norm(Cross(n, U));
			}

			// la part des 32 rayons partis de `o` dans l'hemisphere de `n` qui s'echappent vers le ciel (les vitres
			// passent)
			float32 PartDuCiel(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 n) {
				NkTracerV3 t, b;
				Base(n, t, b);
				int32 freeList = 0;
				for (int32 k = 0; k < 32; ++k) {
					const float32 u = ((float32)k + 0.5f) / 32.f;
					const float32 ct = Root(1.f - u), st = Root(u), ph = 2.39996323f * (float32)k;
					const NkTracerV3 d = Norm(t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + n * ct);
					if (Luminance(TransmissionSurfaces(g, o, d, 1e6f)) > 0.f)
						++freeList;
				}
				return (float32)freeList / 32.f;
			}

			void PortailsDeLaScene(const NkTracerScene &g, NkVector<NkPortalRect> &output) {
				const NkElapsedTime t0 = NkChrono::Now();
				output.Clear();
				NkVector<uint32> vitres;
				for (usize i = 0; i < g.tris.Size(); ++i) {
					const NkTriangle &t = g.tris[i];
					if (t.mat >= 0 && (usize)t.mat < g.s.mats.Size() && g.s.mats[(usize)t.mat].transmission > 0.5f &&
						Dot(Cross(t.e1, t.e2), Cross(t.e1, t.e2)) > 1e-12f)
						vitres.PushBack((uint32)i);
				}
				if (vitres.Empty())
					return;
				// les sommets confondus au millimetre : une table a adressage ouvert -> un indice local
				usize cap = 1u;
				while (cap < vitres.Size() * 6u + 16u)
					cap <<= 1u;
				NkVector<uint64> keys;
				NkVector<int32> ids;
				keys.Resize(cap);
				ids.Resize(cap);
				for (usize k = 0u; k < cap; ++k) {
					keys[k] = 0ull;
					ids[k] = -1;
				}
				NkVector<int32> parent;
				auto vertex = [&](NkTracerV3 p) -> int32 {
					const int32 q[3] = {(int32)math::NkFloor(p.x * 1000.f + 0.5f),
										(int32)math::NkFloor(p.y * 1000.f + 0.5f),
										(int32)math::NkFloor(p.z * 1000.f + 0.5f)};
					const uint64 c = (1ull << 63) | ((uint64)(uint32)(q[0] + (1 << 20)) & 0x1FFFFFull) |
									 (((uint64)(uint32)(q[1] + (1 << 20)) & 0x1FFFFFull) << 21) |
									 (((uint64)(uint32)(q[2] + (1 << 20)) & 0x1FFFFFull) << 42);
					usize h = (usize)Blend(c) & (cap - 1u);
					while (keys[h] && keys[h] != c)
						h = (h + 1u) & (cap - 1u);
					if (!keys[h]) {
						keys[h] = c;
						ids[h] = (int32)parent.Size();
						parent.PushBack((int32)parent.Size());
					}
					return ids[h];
				};
				NkVector<int32> triangleVertices;
				triangleVertices.Resize(vitres.Size() * 3u);
				for (usize i = 0; i < vitres.Size(); ++i) {
					const NkTriangle &t = g.tris[vitres[i]];
					const NkTracerV3 p3[3] = {t.v0, t.v0 + t.e1, t.v0 + t.e2};
					for (int32 j = 0; j < 3; ++j)
						triangleVertices[i * 3u + (usize)j] = vertex(p3[j]);
				}
				for (usize i = 0; i < vitres.Size(); ++i) {
					const int32 a = FindRoot(parent, triangleVertices[i * 3u]);
					for (int32 j = 1; j < 3; ++j) {
						const int32 b = FindRoot(parent, triangleVertices[i * 3u + (usize)j]);
						if (a != b)
							parent[(usize)b] = a;
					}
				}
				// les groupes : (racine, plan) ; la tete de chaine de chaque racine
				NkVector<int32> head;
				head.Resize(parent.Size());
				for (usize k = 0u; k < head.Size(); ++k)
					head[k] = -1;
				NkVector<NkGlassGroup> groups;
				NkVector<int32> groupOf;
				groupOf.Resize(vitres.Size());
				for (usize i = 0; i < vitres.Size(); ++i) {
					const NkTriangle &t = g.tris[vitres[i]];
					const NkTracerV3 cr = Cross(t.e1, t.e2);
					const float32 l = Root(Dot(cr, cr));
					const NkTracerV3 n = cr * (1.f / l);
					const float32 area = 0.5f * l, pl = Dot(n, t.v0);
					const int32 r = FindRoot(parent, triangleVertices[i * 3u]);
					int32 gi = head[(usize)r];
					while (gi >= 0 &&
						   !(Dot(groups[(usize)gi].n0, n) > 0.95f && Abs(groups[(usize)gi].plan0 - pl) < 0.02f))
						gi = groups[(usize)gi].next;
					if (gi < 0) {
						NkGlassGroup G;
						G.root = r;
						G.n0 = n;
						G.plan0 = pl;
						G.next = head[(usize)r];
						groups.PushBack(G);
						gi = (int32)groups.Size() - 1;
						head[(usize)r] = gi;
					}
					NkGlassGroup &G = groups[(usize)gi];
					G.sumPlan += pl * area;
					G.area += area;
					groupOf[i] = gi;
				}
				// le rectangle englobant de chaque groupe, dans son plan
				for (usize i = 0; i < vitres.Size(); ++i) {
					NkGlassGroup &G = groups[(usize)groupOf[i]];
					NkTracerV3 U, V;
					AxesPortail(G.n0, U, V);
					const NkTriangle &t = g.tris[vitres[i]];
					const NkTracerV3 p3[3] = {t.v0, t.v0 + t.e1, t.v0 + t.e2};
					for (int32 j = 0; j < 3; ++j) {
						const float32 u = Dot(p3[j], U), v = Dot(p3[j], V);
						G.bmn[0] = Min(G.bmn[0], u);
						G.bmx[0] = Max(G.bmx[0], u);
						G.bmn[1] = Min(G.bmn[1], v);
						G.bmx[1] = Max(G.bmx[1], v);
					}
				}
				NkVector<NkPortalRect> candidats;
				for (usize k = 0u; k < groups.Size(); ++k) {
					const NkGlassGroup &G = groups[k];
					const float32 du = G.bmx[0] - G.bmn[0], dv = G.bmx[1] - G.bmn[1];
					// 20 x 20 cm au moins, et le rectangle rempli au moins au tiers (pas un groupe en diagonale)
					if (du * dv < 0.04f || G.area < 0.3f * du * dv)
						continue;
					NkTracerV3 U, V;
					AxesPortail(G.n0, U, V);
					NkPortalRect P;
					P.n = G.n0;
					P.c = G.n0 * (G.sumPlan / G.area) + U * G.bmn[0] + V * G.bmn[1];
					P.U = U * du;
					P.V = V * dv;
					P.area = du * dv;
					candidats.PushBack(P);
				}
				// les plus grands d'abord (tri par insertion : quelques centaines)
				for (usize i = 1u; i < candidats.Size(); ++i) {
					const NkPortalRect x = candidats[i];
					usize j = i;
					while (j > 0u && candidats[j - 1u].area < x.area) {
						candidats[j] = candidats[j - 1u];
						--j;
					}
					candidats[j] = x;
				}
				int32 couches = 0, enfermes = 0;
				// (23/11) les faces de chaque portail garde (lui + ses couches) : une vitre a UNE face (sans
				// epaisseur) courbe le chemin qui la traverse (refraction a l'entree, aucune sortie) alors que le rayon
				// du portail va droit -- deux integrandes, un biais (critere_portails17, serie 2 : +8 %). Ces
				// portails-la sont retires (plus bas).
				NkVector<int32> faces;
				for (usize i = 0u; i < candidats.Size(); ++i) {
					const NkPortalRect &P = candidats[i];
					const NkTracerV3 cc = P.c + P.U * 0.5f + P.V * 0.5f;
					int32 deK = -1;
					for (usize k = 0u; k < output.Size() && deK < 0; ++k) {
						const NkPortalRect &K = output[k];
						if (Abs(Dot(P.n, K.n)) < 0.98f || Abs(Dot(cc - K.c, K.n)) > 0.25f)
							continue;
						const float32 u = Dot(cc - K.c, K.U) / Dot(K.U, K.U), v = Dot(cc - K.c, K.V) / Dot(K.V, K.V);
						if (u > -0.05f && u < 1.05f && v > -0.05f && v < 1.05f)
							deK = (int32)k;
					}
					if (deK >= 0) {
						++couches;
						++faces[(usize)deK];
						continue;
					}
					if (output.Size() >= 128u)
						continue;
					const float32 fa = PartDuCiel(g, cc + P.n * 0.01f, P.n),
								  fb = PartDuCiel(g, cc - P.n * 0.01f, P.n * -1.f);
					const float32 fmax = Max(fa, fb), fmin = Min(fa, fb);
					if (fmax < 0.15f || fmin > 0.5f * fmax) {
						++enfermes;
						continue;
					}
					output.PushBack(P);
					faces.PushBack(1);
				}
				// les vitres a une seule face retirees ; NK_TRACEUR_PORTAILS_UNE_FACE=1 les garde (la serie 2, la
				// contre-epreuve)
				int32 oneFace = 0;
				if (!env::GetEnvVar("NK_TRACEUR_PORTAILS_UNE_FACE")) {
					NkVector<NkPortalRect> guards;
					for (usize k = 0u; k < output.Size(); ++k) {
						if (faces[k] >= 2)
							guards.PushBack(output[k]);
						else
							++oneFace;
					}
					output = guards;
				}
				float32 totalArea = 0.f;
				for (usize k = 0u; k < output.Size(); ++k)
					totalArea += output[k].area;
				NkPrintfOutput("[traceur] PORTAILS (trr17) : %d triangle(s) de vitre, %d groupe(s), %d rectangle(s) ; "
							   "%d couche(s) d'un meme "
							   "vitrage, %d sans dehors d'un seul cote, %d a une seule face retire(s) ; %d PORTAIL(S), "
							   "%.2f m2, en %.0f ms\n",
							   (int)vitres.Size(), (int)groups.Size(), (int)candidats.Size(), (int)couches,
							   (int)enfermes, (int)oneFace, (int)output.Size(), (double)totalArea,
							   (NkChrono::Now() - t0).ToMilliseconds());
				for (usize k = 0u; k < output.Size() && k < 6u; ++k)
					NkPrintfOutput(
						"[traceur]   portail %d : coin %.2f %.2f %.2f, %.2f x %.2f m, normale %.2f %.2f %.2f\n", (int)k,
						(double)output[k].c.x, (double)output[k].c.y, (double)output[k].c.z,
						(double)Root(Dot(output[k].U, output[k].U)), (double)Root(Dot(output[k].V, output[k].V)),
						(double)output[k].n.x, (double)output[k].n.y, (double)output[k].n.z);
			}

			// (06/12/2026) LES TACHES DE SOLEIL, SOURCES SECONDAIRES (NK_TRACEUR_TACHES=1, avec les portails ;
			// la carte graphique seulement). La lumiere des murs interieurs vient pour moitie du soleil renvoye par les
			// taches (decomposition_p8a.txt : « soleil indirect » 46 % de la moyenne, 52 % de la variance) ; le tirage
			// du BSDF les trouve rarement. Ici, des taches APPROCHEES : chaque portail ou le soleil entre, coupe en 2 x
			// 2 ; le rayon du centre d'un quart, le long de -soleil (les vitres sautees), donne le plan touche ; le
			// quart PROJETE le long du soleil sur ce plan est la tache (un parallelogramme : coin, U, V, normale
			// tournee vers le soleil) ; son eclairement approche = E x cos x la part du soleil qui passe (9 rayons
			// d'ombre depuis le dedans, vitres comprises). Les 32 plus puissantes (eclairement x aire) sont gardees.
			// Elles ne servent qu'a TIRER des directions : le nuanceur evalue la vraie lumiere au vrai point touche ;
			// une tache mal placee coute du bruit, jamais du biais.
			void TachesDeLaScene(const NkTracerScene &g, const NkVector<NkPortalRect> &po, NkVector<NkPortalRect> &output,
								 NkVector<float32> &eclair) {
				const NkElapsedTime t0 = NkChrono::Now();
				output.Clear();
				eclair.Clear();
				NkTracerV3 s = Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]);
				const float32 ls = Root(Dot(s, s));
				const float32 E = (g.s.sunColor[0] + g.s.sunColor[1] + g.s.sunColor[2]) * g.s.soleilE / 3.f;
				if (ls < 1e-6f || E <= 0.f)
					return;
				s = s * (1.f / ls);
				if (s.y <= 0.f)
					return;
				NkVector<NkPortalRect> cand;
				NkVector<float32> candE;
				int32 withoutSun = 0, withoutPlan = 0;
				for (usize k = 0u; k < po.Size(); ++k) {
					const NkPortalRect &P = po[k];
					const float32 cn = Dot(P.n, s);
					if (Abs(cn) < 0.05f)
						continue;
					const NkTracerV3 outsideIt = cn > 0.f ? P.n : P.n * -1.f; // le cote du soleil
					for (int32 i = 0; i < 2; ++i) {
						for (int32 j = 0; j < 2; ++j) {
							const NkTracerV3 Us = P.U * 0.5f, Vs = P.V * 0.5f;
							const NkTracerV3 a = P.c + Us * (float32)i + Vs * (float32)j;
							// la part du soleil qui passe ce quart (9 rayons d'ombre partis du dedans, a 5 cm : vitres
							// comprises)
							float32 vis = 0.f;
							for (int32 u = 0; u < 3; ++u) {
								for (int32 v = 0; v < 3; ++v) {
									const NkTracerV3 q =
										a + Us * (((float32)u + 0.5f) / 3.f) + Vs * (((float32)v + 0.5f) / 3.f);
									vis += Luminance(TransmissionSurfaces(g, q - outsideIt * 0.05f, s, 1e6f));
								}
							}
							vis /= 9.f;
							if (vis <= 1e-4f) {
								++withoutSun;
								continue;
							}
							// le plan touche par le rayon du centre, le long de -soleil, les vitres sautees (8 au plus)
							NkTracerV3 o = a + Us * 0.5f + Vs * 0.5f - outsideIt * 0.02f;
							const NkTracerV3 d = s * -1.f;
							bool plan = false;
							NkTracerV3 hp = o, nh = s;
							for (int32 attempt = 0; attempt < 8; ++attempt) {
								NkImpact h;
								if (!Tracer(g, o, d, 1e6f, h))
									break;
								const NkTriangle &t = g.tris[(usize)h.sorting];
								hp = o + d * h.t;
								const bool vitre = t.mat >= 0 && (usize)t.mat < g.s.mats.Size() &&
												   g.s.mats[(usize)t.mat].transmission > 0.5f;
								if (vitre) {
									o = hp + d * 1e-3f;
									continue;
								}
								nh = Cross(t.e1, t.e2);
								const float32 ln = Root(Dot(nh, nh));
								if (ln < 1e-12f)
									break;
								nh = nh * (1.f / ln);
								if (Dot(nh, s) < 0.f)
									nh = nh * -1.f;
								plan = true;
								break;
							}
							const float32 cs = Dot(nh, s);
							if (!plan || cs < 0.05f) {
								++withoutPlan;
								continue;
							}
							// la projection le long du soleil sur le plan (hp, nh) : x' = x - s (x - hp).nh / cs
							// (affine)
							NkPortalRect T;
							T.c = a - s * (Dot(a - hp, nh) / cs);
							T.U = Us - s * (Dot(Us, nh) / cs);
							T.V = Vs - s * (Dot(Vs, nh) / cs);
							T.n = nh;
							const NkTracerV3 cr = Cross(T.U, T.V);
							T.area = Root(Dot(cr, cr));
							if (T.area < 1e-6f)
								continue;
							cand.PushBack(T);
							candE.PushBack(E * cs * vis);
						}
					}
				}
				// les 32 plus puissantes (eclairement x aire), par selection ; celles sous 1 % de la plus forte
				// ecartees
				NkVector<uint8> taken;
				taken.Resize(cand.Size());
				for (usize k = 0u; k < cand.Size(); ++k)
					taken[k] = 0u;
				float32 phiMax = 0.f;
				while (output.Size() < 32u) {
					int32 best = -1;
					float32 bv = 0.f;
					for (usize k = 0u; k < cand.Size(); ++k) {
						const float32 phi = candE[k] * cand[k].area;
						if (taken[k] == 0u && phi > bv) {
							bv = phi;
							best = (int32)k;
						}
					}
					if (best < 0 || bv < 0.01f * phiMax)
						break;
					if (phiMax <= 0.f)
						phiMax = bv;
					taken[(usize)best] = 1u;
					output.PushBack(cand[(usize)best]);
					eclair.PushBack(candE[(usize)best]);
				}
				float32 totalArea = 0.f;
				for (usize k = 0u; k < output.Size(); ++k)
					totalArea += output[k].area;
				NkPrintfOutput("[traceur] TACHES DE SOLEIL (guidage des rayons) : %d candidate(s) (%d quart(s) sans "
							   "soleil, %d sans plan) ; "
							   "%d TACHE(S) gardee(s), %.2f m2, en %.0f ms\n",
							   (int)cand.Size(), (int)withoutSun, (int)withoutPlan, (int)output.Size(), (double)totalArea,
							   (NkChrono::Now() - t0).ToMilliseconds());
				for (usize k = 0u; k < output.Size() && k < 8u; ++k)
					NkPrintfOutput("[traceur]   tache %d : coin %.2f %.2f %.2f, %.2f m2, normale %.2f %.2f %.2f, "
								   "eclairement %.3g\n",
								   (int)k, (double)output[k].c.x, (double)output[k].c.y, (double)output[k].c.z,
								   (double)output[k].area, (double)output[k].n.x, (double)output[k].n.y,
								   (double)output[k].n.z, (double)eclair[k]);
			}

			void PortalLightGrid(const NkTracerScene &g, const NkVector<NkPortalRect> &po, const char *v, NkPortalGrid &gp) {
				const NkElapsedTime t0 = NkChrono::Now();
				gp.idx.Clear();
				gp.part.Clear();
				gp.side = 0.f;
				gp.n[0] = gp.n[1] = gp.n[2] = 0;
				// le cote d'une case (m) : chiffres et point decimal (la regle de LightGrid)
				float32 side = 0.f, frac = 0.f;
				bool point = false;
				for (int32 k = 0; v && v[k]; ++k) {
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
				const usize np = po.Size();
				if (side <= 0.f || np == 0u)
					return;
				float32 mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f};
				for (usize i = 0; i < np; ++i) {
					const NkTracerV3 c[4] = {po[i].c, po[i].c + po[i].U, po[i].c + po[i].V, po[i].c + po[i].U + po[i].V};
					for (int32 j = 0; j < 4; ++j) {
						const float32 q[3] = {c[j].x, c[j].y, c[j].z};
						for (int32 a = 0; a < 3; ++a) {
							mn[a] = Min(mn[a], q[a] - 3.f);
							mx[a] = Max(mx[a], q[a] + 3.f);
						}
					}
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
					gp.mn[a] = mn[a];
					gp.n[a] = (int32)((mx[a] - mn[a]) / side) + 1;
				}
				gp.side = side;
				const usize nc = (usize)gp.n[0] * (usize)gp.n[1] * (usize)gp.n[2];
				gp.idx.Resize(nc * (usize)kGpK);
				gp.part.Resize(nc * (usize)kGpK);
				const NkPortalRect *PO = po.Data();
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				auto oneCell = [&](nk_size c) {
					const int32 ix = (int32)(c % (usize)gp.n[0]);
					const int32 iy = (int32)((c / (usize)gp.n[0]) % (usize)gp.n[1]);
					const int32 iz = (int32)(c / ((usize)gp.n[0] * (usize)gp.n[1]));
					const NkTracerV3 ctr = Mk(gp.mn[0] + ((float32)ix + 0.5f) * side, gp.mn[1] + ((float32)iy + 0.5f) * side,
									  gp.mn[2] + ((float32)iz + 0.5f) * side);
					// 1. les kGpT portails de plus fort poids au centre (PoidsPortail du nuanceur sans la normale du
					// point)
					int32 id[kGpT];
					float32 e[kGpT], vu[kGpT];
					int32 n = 0;
					for (usize i = 0; i < np; ++i) {
						const NkPortalRect &P = PO[i];
						const NkTracerV3 dv = P.c + P.U * 0.5f + P.V * 0.5f - ctr;
						const float32 l2 = Max(Dot(dv, dv), 1e-12f);
						const NkTracerV3 w = dv * (1.f / Root(l2));
						const float32 ei = P.area * Max(Abs(Dot(P.n, w)), 0.05f) / Max(l2, P.area);
						if (ei <= 0.f)
							continue;
						if (n < kGpT) {
							id[n] = (int32)i;
							e[n] = ei;
							++n;
						} else {
							int32 m = 0;
							for (int32 k = 1; k < kGpT; ++k)
								if (e[k] < e[m])
									m = k;
							if (ei > e[m]) {
								id[m] = (int32)i;
								e[m] = ei;
							}
						}
					}
					// 2. la part du ciel vue a travers chacun : 5 points de la case x 4 points du portail, jusqu'a
					// l'infini
					const float32 h = 0.3f * side;
					const NkTracerV3 pts[5] = {ctr, ctr + Mk(h, h, h), ctr + Mk(h, -h, -h), ctr + Mk(-h, h, -h),
									   ctr + Mk(-h, -h, h)};
					for (int32 k = 0; k < n; ++k) {
						const NkPortalRect &P = PO[id[k]];
						float32 vis = 0.f;
						for (int32 j = 0; j < 5; ++j)
							for (int32 q = 0; q < 4; ++q) {
								const NkTracerV3 pq = P.c + P.U * ((q & 1) ? 0.75f : 0.25f) + P.V * ((q & 2) ? 0.75f : 0.25f);
								const NkTracerV3 dv = pq - pts[j];
								const float32 dl = Root(Max(Dot(dv, dv), 1e-8f));
								const NkTracerV3 tr = TransmissionSurfaces(g, pts[j], dv * (1.f / dl), 1e6f);
								vis += (tr.x + tr.y + tr.z) * (1.f / 3.f);
							}
						vu[k] = Min(1.f, vis * (1.f / 20.f));
						e[k] *= vu[k];
					}
					// 3. les kGpK meilleurs (tri par selection), avec leur part
					int32 *oi = gp.idx.Data() + (usize)c * (usize)kGpK;
					float32 *op = gp.part.Data() + (usize)c * (usize)kGpK;
					int32 taken = 0;
					for (; taken < kGpK; ++taken) {
						int32 m = -1;
						for (int32 k = 0; k < n; ++k)
							if (e[k] > 0.f && (m < 0 || e[k] > e[m]))
								m = k;
						if (m < 0)
							break;
						oi[taken] = id[m];
						op[taken] = vu[m];
						e[m] = 0.f;
					}
					for (int32 k = taken; k < kGpK; ++k) {
						oi[k] = -1;
						op[k] = 0.f;
					}
				};
				pool.ParallelFor((nk_size)nc, oneCell, (nk_size)64);
				pool.Join();
				usize pleines = 0, entries = 0;
				float64 sumShare = 0.0;
				for (usize c = 0; c < nc; ++c) {
					if (gp.idx[c * (usize)kGpK] >= 0)
						++pleines;
					for (int32 k = 0; k < kGpK; ++k)
						if (gp.idx[c * (usize)kGpK + (usize)k] >= 0) {
							++entries;
							sumShare += (float64)gp.part[c * (usize)kGpK + (usize)k];
						}
				}
				NkPrintfOutput("[traceur] GRILLE DES PORTAILS (guidage des rayons) : %d x %d x %d cases de %.2f m "
							   "(%llu pleines sur %llu), "
							   "%.1f portails par case pleine, part du ciel moyenne %.3f, %.0f ms\n",
							   (int)gp.n[0], (int)gp.n[1], (int)gp.n[2], (float64)side, (unsigned long long)pleines,
							   (unsigned long long)nc, pleines ? (float64)entries / (float64)pleines : 0.0,
							   entries ? sumShare / (float64)entries : 0.0, (NkChrono::Now() - t0).ToMilliseconds());
			}

			// un reel lu dans une variable (signe, chiffres, point decimal ; tout autre caractere separe) ; avance `s`
			bool GuideReal(const char *&s, float32 &v) {
				while (*s && !((*s >= '0' && *s <= '9') || *s == '-' || *s == '.'))
					++s;
				if (!*s)
					return false;
				float32 sign = 1.f;
				if (*s == '-') {
					sign = -1.f;
					++s;
				}
				float32 x = 0.f;
				float32 frac = 1.f;
				bool point = false;
				bool chiffre = false;
				for (; *s; ++s) {
					if (*s == '.' && !point)
						point = true;
					else if (*s >= '0' && *s <= '9') {
						chiffre = true;
						if (point) {
							frac *= 0.1f;
							x += (float32)(*s - '0') * frac;
						} else
							x = x * 10.f + (float32)(*s - '0');
					} else
						break;
				}
				v = sign * x;
				return chiffre;
			}

			// les cases du guide ; faux sans la variable ou sans surface dans la boite (aucun guide)
			bool GuideBuild(const NkTracerScene &g, NkGuideCases &gu) {
				const char *v = env::GetEnvVar("NK_TRACEUR_GUIDAGE");
				if (!v || !v[0])
					return false;
				float32 side = 0.f;
				if (!GuideReal(v, side) || side <= 0.f)
					return false;
				const NkElapsedTime t0 = NkChrono::Now();
				// les reglages : alpha (la part tiree du guide), les essais par direction de l'apprentissage, les cases
				// au plus, la contre-epreuve
				int32 casesMax = 65536;
				if (const char *a = env::GetEnvVar("NK_TRACEUR_GUIDAGE_ALPHA")) {
					float32 x = 0.f;
					if (GuideReal(a, x) && x > 0.f && x < 1.f)
						gu.alpha = x;
				}
				if (const char *a = env::GetEnvVar("NK_TRACEUR_GUIDAGE_ESSAIS")) {
					float32 x = 0.f;
					if (GuideReal(a, x) && x >= 1.f && x <= 256.f)
						gu.essais = (int32)x;
				}
				if (const char *a = env::GetEnvVar("NK_TRACEUR_GUIDAGE_MAX")) {
					float32 x = 0.f;
					if (GuideReal(a, x) && x >= 1024.f && x <= 1048576.f)
						casesMax = (int32)x;
				}
				const char *mu = env::GetEnvVar("NK_TRACEUR_GUIDAGE_MUTATION");
				gu.mutation = mu && mu[0] == '1';
				const char *fu = env::GetEnvVar("NK_TRACEUR_GUIDAGE_FUITE"); // la cle d'avant
				gu.end = (fu && fu[0] == '1') ? 1 : 8;
				// la boite : NK_TRACEUR_GUIDAGE_BOITE=« x0 y0 z0 x1 y1 z1 » ; sinon celle des lampes elargie de 1,5 m
				// (la maison) ; sinon celle de toute la scene
				float32 bmn[3] = {1e30f, 1e30f, 1e30f};
				float32 bmx[3] = {-1e30f, -1e30f, -1e30f};
				bool box = false;
				if (const char *b = env::GetEnvVar("NK_TRACEUR_GUIDAGE_BOITE")) {
					float32 x[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
					int32 k = 0;
					while (k < 6 && GuideReal(b, x[k]))
						++k;
					if (k == 6) {
						for (int32 a = 0; a < 3; ++a) {
							bmn[a] = Min(x[a], x[a + 3]);
							bmx[a] = Max(x[a], x[a + 3]);
						}
						box = true;
					}
				}
				if (!box && g.s.sources.Size() > 0u) {
					for (usize i = 0u; i < g.s.sources.Size(); ++i)
						for (int32 a = 0; a < 3; ++a) {
							bmn[a] = Min(bmn[a], g.s.sources[i].p[a] - 1.5f);
							bmx[a] = Max(bmx[a], g.s.sources[i].p[a] + 1.5f);
						}
					box = true;
				}
				const usize nt = g.tris.Size();
				if (!box) {
					for (usize i = 0u; i < nt; ++i) {
						const NkTriangle &t = g.tris[i];
						const NkTracerV3 q[3] = {t.v0, t.v0 + t.e1, t.v0 + t.e2};
						for (int32 j = 0; j < 3; ++j) {
							bmn[0] = Min(bmn[0], q[j].x);
							bmn[1] = Min(bmn[1], q[j].y);
							bmn[2] = Min(bmn[2], q[j].z);
							bmx[0] = Max(bmx[0], q[j].x);
							bmx[1] = Max(bmx[1], q[j].y);
							bmx[2] = Max(bmx[2], q[j].z);
						}
					}
				}
				if (!(bmx[0] > bmn[0] && bmx[1] > bmn[1] && bmx[2] > bmn[2]))
					return false;
				int32 refused = 0;
				bool deborde = true;
				for (int32 attempt = 0; attempt < 6 && deborde; ++attempt) {
					deborde = false;
					refused = 0;
					gu.side = side;
					for (int32 a = 0; a < 3; ++a) {
						gu.mn[a] = bmn[a];
						const float32 na = (bmx[a] - bmn[a]) / side + 1.f;
						gu.n[a] = na > 32767.f ? 32767 : (int32)na;
						if (gu.n[a] * gu.end > 32767) // l'indice fin tient sur 15 bits, sinon la cle d'avant
							gu.end = 1;
					}
					gu.cap = 1;
					while (gu.cap < 4 * casesMax)
						gu.cap <<= 1;
					gu.k1.Resize((usize)gu.cap);
					gu.k2.Resize((usize)gu.cap);
					gu.ci.Resize((usize)gu.cap);
					for (int32 k = 0; k < gu.cap; ++k) {
						gu.k1[(usize)k] = 0;
						gu.k2[(usize)k] = 0;
						gu.ci[(usize)k] = -1;
					}
					gu.pts.Clear();
					gu.weights.Clear();
					gu.nCases = 0;
					const float32 pas2 = 0.25f * side * side; // l'aire d'un point : (cote / 2)^2
					const float32 inv = 1.f / side;
					for (usize i = 0u; i < nt && !deborde; ++i) {
						const NkTriangle &t = g.tris[i];
						if (t.mat >= 0 && (usize)t.mat < g.s.mats.Size() && g.s.mats[(usize)t.mat].transmission > 0.5f)
							continue; // une vitre : jamais un sommet guide
						const NkTracerV3 c = t.v0 + (t.e1 + t.e2) * (1.f / 3.f);
						if (c.x < bmn[0] - side || c.y < bmn[1] - side || c.z < bmn[2] - side || c.x > bmx[0] + side ||
							c.y > bmx[1] + side || c.z > bmx[2] + side)
							continue;
						const NkTracerV3 cr = Cross(t.e1, t.e2);
						const float32 area2 = Root(Dot(cr, cr));
						if (!(area2 > 0.f))
							continue;
						const float32 area = 0.5f * area2;
						const NkTracerV3 nt3 = cr * (1.f / area2);
						const uint64 ht = Blend((uint64)i * 0x9E3779B97F4A7C15ULL + 1u);
						int32 np = 1;
						float32 wpt = area;
						if (area < pas2) {
							// un petit triangle : un point avec la probabilite aire / pas2, de poids pas2 (l'aire
							// comptee reste juste)
							if (GuideRandom(ht) * pas2 >= area)
								continue;
							wpt = pas2;
						} else {
							const float32 q = area / pas2;
							np = q > 65536.f ? 65536 : (int32)math::NkCeil(q);
							wpt = area / (float32)np;
						}
						for (int32 k = 0; k < np && !deborde; ++k) {
							// la suite R2 (Roberts), decalee par triangle, repliee dans le triangle : des points bien
							// repartis
							const float64 r1 =
								0.5 + (float64)k * 0.7548776662466927 + (float64)(ht & 0xffffffULL) / 16777216.0;
							const float64 r2 = 0.5 + (float64)k * 0.5698402909980532 +
											   (float64)((ht >> 24) & 0xffffffULL) / 16777216.0;
							float32 a1 = (float32)(r1 - (float64)(int64)r1);
							float32 a2 = (float32)(r2 - (float64)(int64)r2);
							if (a1 + a2 > 1.f) {
								a1 = 1.f - a1;
								a2 = 1.f - a2;
							}
							const NkTracerV3 p = t.v0 + t.e1 * a1 + t.e2 * a2;
							const float32 fx = (p.x - gu.mn[0]) * inv;
							const float32 fy = (p.y - gu.mn[1]) * inv;
							const float32 fz = (p.z - gu.mn[2]) * inv;
							if (fx < 0.f || fy < 0.f || fz < 0.f || fx >= (float32)gu.n[0] || fy >= (float32)gu.n[1] ||
								fz >= (float32)gu.n[2])
								continue;
							const int32 ix = (int32)fx;
							const int32 iy = (int32)fy;
							const int32 iz = (int32)fz;
							const uint64 hk = Blend(((uint64)i << 20) ^ (uint64)k);
							for (int32 sg = 0; sg < 2; ++sg) {
								const NkTracerV3 nn = sg == 0 ? nt3 : nt3 * -1.f;
								const int32 cl = GuideClass(nn);
								// le long de l'axe de l'orientation, l'indice fin (cote / fin) : voir NkGuideCases::fin
								int32 jx = ix;
								int32 jy = iy;
								int32 jz = iz;
								if (gu.end > 1) {
									const int32 ax = cl >> 1;
									const int32 jf = (int32)((ax == 0 ? fx : (ax == 1 ? fy : fz)) * (float32)gu.end);
									if (ax == 0)
										jx = jf;
									else if (ax == 1)
										jy = jf;
									else
										jz = jf;
								}
								const int32 c1 = jx | (jy << 16);
								const int32 c2 = jz | (cl << 16);
								int32 pl = (int32)(GuideHash(jx, jy, jz, cl) & (uint32)(gu.cap - 1));
								int32 testCase = -1;
								int32 e = 0;
								for (; e < kGuSondes; ++e) {
									if (gu.ci[(usize)pl] < 0)
										break;
									if (gu.k1[(usize)pl] == c1 && gu.k2[(usize)pl] == c2) {
										testCase = gu.ci[(usize)pl];
										break;
									}
									pl = (pl + 1) & (gu.cap - 1);
								}
								if (testCase < 0) {
									if (e >= kGuSondes) {
										++refused;
										continue;
									}
									if (gu.nCases >= casesMax) {
										deborde = true;
										break;
									}
									testCase = gu.nCases;
									++gu.nCases;
									gu.k1[(usize)pl] = c1;
									gu.k2[(usize)pl] = c2;
									gu.ci[(usize)pl] = testCase;
									for (int32 r = 0; r < kGuR * 6; ++r)
										gu.pts.PushBack(0.f);
									gu.weights.PushBack(0.f);
								}
								// le reservoir pondere : chaque place prend le point avec la probabilite (son aire) /
								// (l'aire vue)
								gu.weights[(usize)testCase] += wpt;
								const float32 W = gu.weights[(usize)testCase];
								for (int32 r = 0; r < kGuR; ++r) {
									if (GuideRandom(hk * 31u + (uint64)(sg * kGuR + r) + 7u) * W < wpt) {
										float32 *q = &gu.pts[((usize)testCase * (usize)kGuR + (usize)r) * 6u];
										q[0] = p.x;
										q[1] = p.y;
										q[2] = p.z;
										q[3] = nn.x;
										q[4] = nn.y;
										q[5] = nn.z;
									}
								}
							}
						}
					}
					if (deborde) {
						NkPrintfOutput("[traceur] GUIDAGE : plus de %d cases au cote %.3f m ; le cote passe a %.3f m\n",
									   (int)casesMax, (double)side, (double)(side * 1.5f));
						side *= 1.5f;
					}
				}
				NkPrintfOutput("[traceur] GUIDAGE (guidage des rayons) : %d cases de %.3f m (%d x %d x %d, 6 "
							   "orientations), boite %.1f %.1f %.1f -> "
							   "%.1f %.1f %.1f, table %d, %d point(s) refuse(s) ; alpha %.2f, %d essais par "
							   "direction%s ; tranches le long de "
							   "la normale %d ; %.0f ms\n",
							   (int)gu.nCases, (double)gu.side, (int)gu.n[0], (int)gu.n[1], (int)gu.n[2],
							   (double)bmn[0], (double)bmn[1], (double)bmn[2], (double)bmx[0], (double)bmx[1],
							   (double)bmx[2], (int)gu.cap, (int)refused, (double)gu.alpha, (int)gu.essais,
							   gu.mutation ? " -- MUTATION : la densite du BSDF seule" : "", (int)gu.end,
							   (NkChrono::Now() - t0).ToMilliseconds());
				return !deborde && gu.nCases > 0;
			}
		} // namespace pt_interne

		bool NkTcEmpaqueter(NkTcPacket &p) {
			NkTracerScene &g = G();
			if (!g.isReady)
				return false;
			p.scene.Clear();
			p.maps.Clear();
			// (20/11/2026) G6 : LA TAILLE RESERVEE D'AVANCE (listes\critere_g6_envoi.txt). La maison
			// assemblee pousse 315 M flottants (1,26 Go) : sans reserve, le vecteur doublait une vingtaine de fois
			// (~2,5 Go recopies, des pages neuves a chaque fois : 4 a 7 s). Une borne SUPERIEURE de chaque table
			// ci-dessous (alignements compris, 3 vec4 au plus chacun) ; une table plus grande que prevu retomberait sur
			// le doublement, jamais sur une faute. NK_EMPAQUETER_SANS_RESERVE=1 : le chemin d'avant (la
			// contre-epreuve).
			const NkElapsedTime tE00 = NkChrono::Now();
			// (05/12/2026) LES CASES DU GUIDE (GuideBuild ; sans NK_TRACEUR_GUIDAGE : rien, le paquet d'avant)
			NkGuideCases gu;
			const bool guide = GuideBuild(g, gu);
			usize reserveScene = 0u, reserveTexels = 0u;
			if (!env::GetEnvVar("NK_EMPAQUETER_SANS_RESERVE")) {
				const usize nm = g.s.mats.Size();
				usize v4 = 2u * g.nodes.Size() + 4u * g.order.Size() + 2u * (g.s.N.Size() / 3u) + 4u * nm +
						   4u * g.s.sources.Size() +
						   (usize)(g.s.cielW > 0 ? g.s.cielW : 0) * (usize)(g.s.cielH > 0 ? g.s.cielH : 0) + nm +
						   (1u + nm + 4u) + g.cobj.Size() + 8u * 4u + 16u;
				if (env::GetEnvVar("NK_TRACEUR_PORTAILS"))
					v4 += 4u * 128u + 4u; // la table des portails
				if (g.grid)
					v4 += 2u + g.grIdx.Size() / 2u + 4u; // (04/12/2026) la grille des lampes
				if (guide)								 // (05/12/2026) l'en-tete, la table, les points, les cumuls
					v4 += 4u + (usize)gu.cap + (usize)gu.nCases * (usize)(2 * kGuR + 1 + 128) + 4u;
				usize texels = 8u;
				for (int32 c = 0; c < NK_MaterialClass_Count; ++c)
					if (g.maps[c].w > 0)
						texels += (usize)g.maps[c].w * (usize)g.maps[c].h;
				for (usize k = 0; k < g.cobj.Size(); ++k)
					texels += (usize)g.cobj[k].w * (usize)g.cobj[k].h + 4u;
				reserveScene = v4 * 4u;
				reserveTexels = texels;
				p.scene.Reserve(reserveScene);
				p.maps.Reserve(reserveTexels);
			}
			auto pushed = [&](float32 a, float32 b, float32 c, float32 d) {
				p.scene.PushBack(a);
				p.scene.PushBack(b);
				p.scene.PushBack(c);
				p.scene.PushBack(d);
			};
			// (11/11/2026, nkcraft-arbres) LES DEBUTS DE TABLE ALIGNES SUR 4 vec4 : leurs decalages voyagent en
			// FLOTTANTS (uniforme, ou S.d[X].z) ; au-dela de 2^24 vec4 (268 Mo), un flottant ne tient plus que les
			// entiers pairs, puis multiples de 4 (jusqu'a 2^26 = 1 Go). La maison de l'archviz avec ses 38 arbres
			// faisait 677 Mo : les decalages de ses matieres tombaient a cote et l'image sortait blanche et magenta.
			// Les indices DANS une table se calculent en entiers dans le nuanceur (base + i) : seul le debut doit etre
			// exact.
			auto aligner = [&]() {
				while ((p.scene.Size() / 4) % 4 != 0)
					pushed(0.f, 0.f, 0.f, 0.f);
			};
			// G6 : le chrono de chaque table (le temoin EMBALLAGE plus bas)
			const NkElapsedTime tE0 = NkChrono::Now();
			// noeuds : (min, g), (max, nb) ; les indices tiennent dans un flottant (< 2^24)
			p.offNodes = 0;
			for (usize i = 0; i < g.nodes.Size(); ++i) {
				const NkTracerNode &n = g.nodes[i];
				pushed(n.mn[0], n.mn[1], n.mn[2], NkTcBits(n.g)); // (13/11) au bit pres (NkTcBits)
				pushed(n.mx[0], n.mx[1], n.mx[2], (float32)n.nb);
			}
			// (13/11) NK_TRACEUR_REMPLISSAGE=<n> : n vec4 vides avant les triangles -- le banc des grandes scenes :
			// tous les decalages qui suivent depassent 2^24 sans fabriquer des millions de triangles
			if (const char *rv = env::GetEnvVar("NK_TRACEUR_REMPLISSAGE")) {
				int64 nr = 0;
				for (const char *c = rv; *c >= '0' && *c <= '9'; ++c)
					nr = nr * 10 + (int64)(*c - '0');
				for (int64 k = 0; k < nr; ++k)
					pushed(0.f, 0.f, 0.f, 0.f);
				NkPrintfOutput("[traceur-gpu] REMPLISSAGE de banc : %lld vec4 avant les triangles\n", (long long)nr);
			}
			const NkElapsedTime tE1 = NkChrono::Now();
			// triangles DANS L'ORDRE DES FEUILLES : (v0, mat), (e1, i0), (e2, i1), (i2, -, -, -)
			aligner();
			p.offTris = (int32)(p.scene.Size() / 4);
			for (usize i = 0; i < g.order.Size(); ++i) {
				const NkTriangle &t = g.tris[g.order[i]];
				pushed(t.v0.x, t.v0.y, t.v0.z, (float32)t.mat);
				pushed(t.e1.x, t.e1.y, t.e1.z, NkTcBits((int32)t.i0)); // (13/11) au bit pres : 20 M sommets > 2^24
				pushed(t.e2.x, t.e2.y, t.e2.z, NkTcBits((int32)t.i1));
				pushed(NkTcBits((int32)t.i2), 0.f, 0.f, 0.f);
			}
			const NkElapsedTime tE2 = NkChrono::Now();
			// sommets : (normale, u), (v, -, -, -)
			aligner();
			p.offVertices = (int32)(p.scene.Size() / 4);
			const usize nv = g.s.N.Size() / 3;
			for (usize i = 0; i < nv; ++i) {
				pushed(g.s.N[i * 3], g.s.N[i * 3 + 1], g.s.N[i * 3 + 2], g.s.UV[i * 2]);
				pushed(g.s.UV[i * 2 + 1], 0.f, 0.f, 0.f);
			}
			const NkElapsedTime tE3a = NkChrono::Now();
			// matieres : (couleur, rugosite), (metal, transmission, emission, classe), (tuile, couleur propre, -, -),
			// (moyenne de la carte, -)
			aligner();
			p.offMats = (int32)(p.scene.Size() / 4);
			int32 nVitresMinces = 0; // (05/12/2026)
			for (usize i = 0; i < g.s.mats.Size(); ++i) {
				const NkScMateriau &m = g.s.mats[i];
				const bool map = m.className >= 0 && m.className < NK_MaterialClass_Count && g.maps[m.className].w > 0;
				pushed(m.color[0], m.color[1], m.color[2], m.rugosite);
				pushed(m.metal, m.transmission, m.emission, map ? (float32)m.className : -1.f);
				pushed(m.tile, map && NkMatiereDe(m.className).ownColor ? 1.f : 0.f, m.lustre,
					   m.lustreRug); // (10/11) z, w : le lustre
				// (02/12/2026) .w : l'indice du dielectrique (traceur_chemins.comp.nksl, gIndice) ; 0
				// (le defaut) : le verre, 1,5, le paquet d'avant au bit pres. (v d'avant, gardee : .w = 0 toujours.)
				// (05/12/2026) LA VITRE MINCE (NkTcVitreMince, option) : .w NEGATIF pour une matiere a
				// transmission dont la bibliotheque dit « vitre_mince » ; |w| est l'indice (1,5 par defaut). Le
				// nuanceur d'avant lit un indice negatif comme 0 (le verre, 1,5) : sans NK_VITRE_MINCE, rien ne change.
				// Sans l'option : le paquet d'avant au bit pres.
				float32 iw = m.index;
				if (NkTcVitreMince() && m.vitreMince > 0.5f && m.transmission > 0.5f) {
					iw = -(m.index > 0.5f ? m.index : 1.5f);
					++nVitresMinces;
				}
				if (map)
					pushed(g.maps[m.className].moy[0], g.maps[m.className].moy[1], g.maps[m.className].moy[2], iw);
				else
					pushed(1.f, 1.f, 1.f, iw);
			}
			if (NkTcVitreMince())
				NkPrintfOutput("[traceur] VITRE MINCE (NK_TRACEUR_VITRE_MINCE) : %d matiere(s) a faces paralleles\n",
							   (int)nVitresMinces);
			// sources : (p, type), (axe, cos), (couleur, intensite), (rayon, puissance, repartition cumulee, -)
			aligner();
			p.offSources = (int32)(p.scene.Size() / 4);
			p.nSources = (int32)g.s.sources.Size();
			for (usize i = 0; i < g.s.sources.Size(); ++i) {
				const NkScSource &q = g.s.sources[i];
				pushed(q.p[0], q.p[1], q.p[2], (float32)q.type);
				pushed(q.dir[0], q.dir[1], q.dir[2], q.cosExt);
				pushed(q.color[0], q.color[1], q.color[2], q.intensite);
				pushed(q.radius, q.puissance, g.cdfSources[i], 0.f);
			}
			p.totalPower = g.totalPower;
			const NkElapsedTime tE3 = NkChrono::Now();
			// cartes : RGBA8 empaquete (r en poids faible)
			for (int32 c = 0; c < NK_MaterialClass_Count; ++c) {
				p.mapOff[c] = -1;
				p.mapW[c] = 0;
				p.mapH[c] = 0;
				const NkTracerMap &k = g.maps[c];
				if (k.w <= 0)
					continue;
				p.mapOff[c] = (int32)p.maps.Size();
				p.mapW[c] = k.w;
				p.mapH[c] = k.h;
				const usize n = (usize)k.w * (usize)k.h;
				for (usize i = 0; i < n; ++i)
					p.maps.PushBack((uint32)k.rgb[i * 3] | ((uint32)k.rgb[i * 3 + 1] << 8) |
									  ((uint32)k.rgb[i * 3 + 2] << 16));
			}
			if (p.maps.Empty())
				p.maps.PushBack(0u);
			// l'ambiance
			for (int32 a = 0; a < 3; ++a) {
				p.soleilDir[a] = g.s.soleilDir[a];
				p.soleilE[a] = g.s.sunColor[a] * g.s.soleilE;
				p.zenith[a] = g.s.cielZenith[a];
				p.horizon[a] = g.s.cielHorizon[a];
			}
			p.cielIntensite = g.s.cielIntensite;
			p.cosSoleil = g.s.sunCosHalfAngle; // (03/12/2026) le type de ciel
			// (10/11/2026) le ciel en table, a la suite (rgb, 0) ; offCiel = 0 : le degrade
			p.offCiel = 0;
			p.cielW = p.cielH = 0;
			if (g.s.cielW > 0 && g.s.cielH > 0 && g.s.cielTable.Size() >= (usize)g.s.cielW * (usize)g.s.cielH * 3u) {
				aligner();
				p.offCiel = (int32)(p.scene.Size() / 4);
				p.cielW = g.s.cielW;
				p.cielH = g.s.cielH;
				const usize n = (usize)g.s.cielW * (usize)g.s.cielH;
				for (usize i = 0; i < n; ++i)
					pushed(g.s.cielTable[i * 3], g.s.cielTable[i * 3 + 1], g.s.cielTable[i * 3 + 2], 0.f);
				// (08/12/2026) INSTRUMENT DE BANC, pas un correctif : sous la seule variable de banc
				// NK_EAU23_INSTRUMENT=<dossier>, la table du ciel REELLEMENT envoyee au nuanceur, son intensite
				// (P.zen.w) et le soleil, ecrits pour la comparer au cube du temps reel (ETAT_cour-temps-reel-23, etape
				// 1). Absente : rien.
				if (const char *folder23 = env::GetEnvVar("NK_EAU23_INSTRUMENT")) {
					NkVector<nk_uint8> bytes23;
					bytes23.Resize(n * 3u * sizeof(float32));
					const nk_uint8 *src23 = (const nk_uint8 *)g.s.cielTable.Data();
					for (usize i = 0; i < bytes23.Size(); ++i)
						bytes23[i] = src23[i];
					char path23[600];
					NkSnprintf(path23, sizeof(path23), "%s/ciel_tr23.f32", folder23);
					const bool ok23 = NkFile::WriteAllBytes(path23, bytes23);
					NkPrintfOutput(
						"[eau23] TRACEUR : table %dx%d, intensite %.6f, vers le soleil %.5f %.5f %.5f -> %s : %s\n",
						(int)g.s.cielW, (int)g.s.cielH, (double)g.s.cielIntensite, (double)g.s.soleilDir[0],
						(double)g.s.soleilDir[1], (double)g.s.soleilDir[2], path23, ok23 ? "ecrite" : "ECHEC");
				}
			}
			// (10/11/2026) le vernis et les paillettes : un vec4 par matiere, a la suite, s'il y en a
			p.offVernis = 0;
			bool vernies = false;
			for (usize i = 0; i < g.s.mats.Size(); ++i)
				if (g.s.mats[i].vernis > 0.f || g.s.mats[i].paillettes > 0.f)
					vernies = true;
			if (vernies) {
				aligner();
				p.offVernis = (int32)(p.scene.Size() / 4);
				for (usize i = 0; i < g.s.mats.Size(); ++i) {
					const NkScMateriau &m = g.s.mats[i];
					const bool v = m.transmission <= 0.5f;
					pushed(v ? m.vernis : 0.f, Max(m.vernisRug, 0.03f), v ? m.paillettes : 0.f,
						   NkCpFlakeSize(m.flakeDensity));
				}
			}
			// (03/12/2026) l'absorption en volume des dielectriques : un vec4 par matiere, a la suite, SEULEMENT
			// si un dielectrique en porte une (le nuanceur lit P.cartes[2].w ; 0 : le paquet d'avant au mot pres)
			p.offAbsorption = 0;
			bool absorbantes = false;
			for (usize i = 0; i < g.s.mats.Size(); ++i) {
				const NkScMateriau &m = g.s.mats[i];
				if (m.transmission > 0.5f && (m.absorption[0] > 0.f || m.absorption[1] > 0.f || m.absorption[2] > 0.f))
					absorbantes = true;
			}
			if (absorbantes) {
				aligner();
				p.offAbsorption = (int32)(p.scene.Size() / 4);
				for (usize i = 0; i < g.s.mats.Size(); ++i) {
					const NkScMateriau &m = g.s.mats[i];
					const bool v = m.transmission > 0.5f;
					pushed(v ? m.absorption[0] : 0.f, v ? m.absorption[1] : 0.f, v ? m.absorption[2] : 0.f, 0.f);
				}
			}
			// (11/11/2026, nkcraft-arbres) LES CARTES D'OBJET, LE MASQUE ET LA FEUILLE MINCE : une table a la suite,
			// lue par le nuanceur par P.cartes[15].w (0 dans les executables d'avant : rien de neuf) --
			//   [offObject]              (nombre de matieres, nombre de cartes, decalage des descripteurs, -)
			//   [offObject + 1 + mat]    (carte, seuil d'alpha, translucide, normale + 1) ; carte = -1 : aucune ;
			//                           normale + 1 = 0 : aucune (13/11, les photos CC0)
			//   [descripteurs + i]      (decalage des texels dans `cartes`, largeur, hauteur, alpha = rugosite ? 1 : 0)
			// Les texels : RGBA8 empaquete (r en poids faible, alpha en poids fort), a la suite des cartes des classes.
			// Table posee SEULEMENT si une matiere s'en sert : les scenes d'avant gardent leur paquet au mot pres.
			p.offObject = 0;
			bool object = false;
			for (usize i = 0; i < g.s.mats.Size(); ++i)
				if ((i < g.mapOf.Size() && g.mapOf[i] >= 0) || (i < g.normalOf.Size() && g.normalOf[i] >= 0) ||
					g.s.mats[i].translucide > 0.f || g.s.mats[i].mask > 0.f)
					object = true;
			if (object) {
				aligner();
				p.offObject = (int32)(p.scene.Size() / 4);
				const int32 nm = (int32)g.s.mats.Size(), nc = (int32)g.cobj.Size();
				const int32 offDesc = (p.offObject + 1 + nm + 3) / 4 * 4;  // aligne (voir aligner)
				pushed((float32)nm, (float32)nc, NkTcBits(offDesc), 0.f); // (13/11) offDesc au bit pres
				for (int32 i = 0; i < nm; ++i) {
					const NkScMateriau &m = g.s.mats[(usize)i];
					const int32 ic = (usize)i < g.mapOf.Size() ? g.mapOf[(usize)i] : -1;
					const int32 inr = (usize)i < g.normalOf.Size() ? g.normalOf[(usize)i] : -1;
					const bool v = m.transmission <= 0.5f;
					// (13/11) .w : la carte NORMALE d'une photo + 1 (0 : aucune -- le zero des paquets d'avant)
					pushed((float32)ic, ic >= 0 ? m.mask : 0.f, v ? Max(0.f, Min(1.f, m.translucide)) : 0.f,
						   (float32)(inr + 1));
				}
				if (p.maps.Size() == 1 && p.maps[0] == 0u) {
					bool noClass = true;
					for (int32 c = 0; c < NK_MaterialClass_Count; ++c)
						if (p.mapOff[c] >= 0)
							noClass = false;
					if (noClass)
						p.maps.Clear(); // le mot de remplissage n'a plus lieu d'etre
				}
				aligner(); // les descripteurs commencent en offDesc
				for (int32 k = 0; k < nc; ++k) {
					while (p.maps.Size() % 4u != 0u)
						p.maps.PushBack(0u); // le debut des texels, exact en flottant au-dela de 2^24 (multiple de 4)
					const NkObjectMap &co = g.cobj[(usize)k];
					// (13/11) .w > 0 : une PHOTO -- les UV divisees par .w (metres par repetition) et l'alpha de la
					// couleur est la RUGOSITE, pas un masque ; 0 : la carte d'objet d'avant
					pushed(NkTcBits((int32)p.maps.Size()), (float32)co.w, (float32)co.h,
						   co.scale); // (13/11) au bit pres
					const usize n = (usize)co.w * (usize)co.h;
					for (usize i = 0; i < n; ++i)
						p.maps.PushBack((uint32)co.rgba[i * 4] | ((uint32)co.rgba[i * 4 + 1] << 8) |
										  ((uint32)co.rgba[i * 4 + 2] << 16) | ((uint32)co.rgba[i * 4 + 3] << 24));
				}
				if (p.maps.Empty())
					p.maps.PushBack(0u);
			}
			// (20/11/2026) LES PORTAILS DE LUMIERE (NK_TRACEUR_PORTAILS=1, opt-in) : la table a la suite
			// (voir PortailsDeLaScene) ; sans la variable, ni table ni definition NK_PORTAILS : le paquet et le
			// nuanceur d'avant
			p.offPortails = 0;
			p.nPortails = 0;
			if (env::GetEnvVar("NK_TRACEUR_PORTAILS")) {
				NkVector<NkPortalRect> po;
				PortailsDeLaScene(g, po);
				if (!po.Empty()) {
					aligner();
					p.offPortails = (int32)(p.scene.Size() / 4);
					p.nPortails = (int32)po.Size();
					for (usize k = 0u; k < po.Size(); ++k) {
						const NkPortalRect &P = po[k];
						pushed(P.c.x, P.c.y, P.c.z, P.area);
						pushed(P.U.x, P.U.y, P.U.z, Dot(P.U, P.U));
						pushed(P.V.x, P.V.y, P.V.z, Dot(P.V, P.V));
						pushed(P.n.x, P.n.y, P.n.z, 0.f);
					}
					// (06/12/2026) LES TACHES DE SOLEIL (TachesDeLaScene ; NK_TRACEUR_TACHES=1) : juste apres les
					// portails, un en-tete (nombre, -, -, -) puis 4 vec4 par tache comme un portail, l'eclairement en
					// .w du 4e ; NkTracerGPU.cpp definit NK_TACHES avec la meme condition. Sans la variable : rien, le
					// paquet d'avant.
					const char *ta = env::GetEnvVar("NK_TRACEUR_TACHES");
					if (ta && ta[0] == '1') {
						NkVector<NkPortalRect> tt;
						NkVector<float32> te;
						TachesDeLaScene(g, po, tt, te);
						pushed((float32)tt.Size(), 0.f, 0.f, 0.f);
						for (usize k = 0u; k < tt.Size(); ++k) {
							const NkPortalRect &T = tt[k];
							pushed(T.c.x, T.c.y, T.c.z, T.area);
							pushed(T.U.x, T.U.y, T.U.z, Dot(T.U, T.U));
							pushed(T.V.x, T.V.y, T.V.z, Dot(T.V, T.V));
							pushed(T.n.x, T.n.y, T.n.z, te[k]);
						}
					}
					// (06/12/2026) LA GRILLE DES PORTAILS VISIBLES (PortalLightGrid ; NK_TRACEUR_GRILLE_PORTAILS=
					// <cote>) : juste apres les taches (ou les portails), (min, cote), (nx, ny, nz, -), puis par case 8
					// vec4 (indice en bits, part) x 2 ; NkTracerGPU.cpp definit NK_GRILLE_PORTAILS avec la meme
					// condition. Une grille vide (cote 0) laisse le nuanceur au tirage d'avant. Sans la variable :
					// rien, le paquet d'avant.
					const char *gpv = env::GetEnvVar("NK_TRACEUR_GRILLE_PORTAILS");
					if (gpv && gpv[0] && !(gpv[0] == '0' && gpv[1] == 0)) {
						NkPortalGrid gp;
						PortalLightGrid(g, po, gpv, gp);
						pushed(gp.mn[0], gp.mn[1], gp.mn[2], gp.side);
						pushed((float32)gp.n[0], (float32)gp.n[1], (float32)gp.n[2], 0.f);
						for (usize k = 0u; k + 1u < gp.idx.Size(); k += 2u)
							pushed(NkTcBits(gp.idx[k]), gp.part[k], NkTcBits(gp.idx[k + 1u]), gp.part[k + 1u]);
					}
				}
			}
			// (04/12/2026) LA GRILLE DES LAMPES (LightGrid ; sans NK_TRACEUR_GRILLE_LAMPES : ni table ni
			// definition NK_GRILLE_LAMPES, le paquet d'avant au mot pres)
			p.offGrid = 0;
			if (g.grid) {
				aligner();
				p.offGrid = (int32)(p.scene.Size() / 4);
				pushed(g.grMin[0], g.grMin[1], g.grMin[2], g.grCase);
				pushed((float32)g.grN[0], (float32)g.grN[1], (float32)g.grN[2],
					   g.gridMutation ? -g.grAlpha : g.grAlpha);
				const usize nk = g.grIdx.Size();
				for (usize k = 0u; k + 1u < nk; k += 2u)
					pushed(NkTcBits(g.grIdx[k]), g.grCdf[k], NkTcBits(g.grIdx[k + 1u]), g.grCdf[k + 1u]);
			}
			// (05/12/2026) LE GUIDE (GuideBuild ; lu par P.cartes[4].w, voir GuideCase du nuanceur) :
			// (min, cote), (nx, ny, nz, alpha), (table, cases, points, cumuls en bits), (16, 32, mutation, essais), la
			// table (cle 1, cle 2, case), kGuR points par case (position, 1 ; normale, 0), puis 128 vec4 de cumul par
			// case, a zero (la carte les apprend). Sans la variable : ni bloc ni definition NK_GUIDAGE, le paquet
			// d'avant au mot pres.
			p.offGuide = 0;
			p.guideCases = 0;
			p.guideOffCumuls = 0;
			if (guide) {
				aligner();
				p.offGuide = (int32)(p.scene.Size() / 4);
				const int32 offPts = p.offGuide + 4 + gu.cap;
				// (05/12, 01 h) entre les points et les cumuls : un vec4 par case, son ECLAIREMENT appris (x ;
				// GuRegarde du nuanceur)
				const int32 offCum = offPts + gu.nCases * kGuR * 2 + gu.nCases;
				pushed(gu.mn[0], gu.mn[1], gu.mn[2], gu.side);
				pushed((float32)gu.n[0], (float32)gu.n[1], (float32)gu.n[2], gu.alpha);
				pushed(NkTcBits(gu.cap), NkTcBits(gu.nCases), NkTcBits(offPts), NkTcBits(offCum));
				// le premier mot portait 16 (les bandes, lu par personne) : il porte `fin`, les tranches le
				// long de la normale (NkGuideCases::fin ; lu par GuideCaseBrute sous NK_GUIDAGE_FIN et par GuideVider)
				pushed(NkTcBits(gu.end), NkTcBits(32), gu.mutation ? 1.f : 0.f, NkTcBits(gu.essais));
				for (int32 k = 0; k < gu.cap; ++k)
					pushed(NkTcBits(gu.k1[(usize)k]), NkTcBits(gu.k2[(usize)k]), NkTcBits(gu.ci[(usize)k]), 0.f);
				for (usize k = 0u; k < (usize)gu.nCases * (usize)kGuR; ++k) {
					const float32 *q = &gu.pts[k * 6u];
					pushed(q[0], q[1], q[2], 1.f);
					pushed(q[3], q[4], q[5], 0.f);
				}
				for (int32 k = 0; k < gu.nCases; ++k)
					pushed(0.f, 0.f, 0.f, 0.f); // l'eclairement appris, a zero avant la premiere iteration
				for (usize k = 0u; k < (usize)gu.nCases * 128u; ++k)
					pushed(0.f, 0.f, 0.f, 0.f);
				p.guideCases = gu.nCases;
				p.guideOffCumuls = offCum;
			}
			// le temoin de la reserve (G6) : la borne doit couvrir le paquet, sinon le vecteur a double
			const NkElapsedTime tE4 = NkChrono::Now();
			NkPrintfOutput("[traceur] EMBALLAGE : %llu flottants pour %llu reserves, %llu texels pour %llu%s ; reserve "
						   "%.0f, noeuds %.0f, "
						   "triangles %.0f, sommets %.0f, matieres et sources %.0f, cartes et le reste %.0f ms\n",
						   (unsigned long long)p.scene.Size(), (unsigned long long)reserveScene,
						   (unsigned long long)p.maps.Size(), (unsigned long long)reserveTexels,
						   (reserveScene > 0u && (p.scene.Size() > reserveScene || p.maps.Size() > reserveTexels))
							   ? " : BORNE DEPASSEE"
							   : "",
						   (tE0 - tE00).ToMilliseconds(), (tE1 - tE0).ToMilliseconds(), (tE2 - tE1).ToMilliseconds(),
						   (tE3a - tE2).ToMilliseconds(), (tE3 - tE3a).ToMilliseconds(), (tE4 - tE3).ToMilliseconds());
			return true;
		}

		// (19/11/2026) LES SEULES LUMIERES DU PAQUET : les memes valeurs que NkTcEmpaqueter pour les
		// sources, la table du ciel et l'ambiance, rien d'autre (voir l'en-tete).
		bool NkTcEmpaqueterLumieres(NkTcPacket &p) {
			NkTracerScene &g = G();
			if (!g.isReady)
				return false;
			p.scene.Clear();
			p.maps.Clear();
			const usize nCiel =
				(g.s.cielW > 0 && g.s.cielH > 0 && g.s.cielTable.Size() >= (usize)g.s.cielW * (usize)g.s.cielH * 3u)
					? (usize)g.s.cielW * (usize)g.s.cielH
					: 0u;
			p.scene.Reserve((g.s.sources.Size() * 4u + nCiel) * 4u);
			auto pushed = [&](float32 a, float32 b, float32 c, float32 d) {
				p.scene.PushBack(a);
				p.scene.PushBack(b);
				p.scene.PushBack(c);
				p.scene.PushBack(d);
			};
			p.offSources = 0;
			p.nSources = (int32)g.s.sources.Size();
			for (usize i = 0; i < g.s.sources.Size(); ++i) {
				const NkScSource &q = g.s.sources[i];
				pushed(q.p[0], q.p[1], q.p[2], (float32)q.type);
				pushed(q.dir[0], q.dir[1], q.dir[2], q.cosExt);
				pushed(q.color[0], q.color[1], q.color[2], q.intensite);
				pushed(q.radius, q.puissance, g.cdfSources[i], 0.f);
			}
			p.totalPower = g.totalPower;
			for (int32 a = 0; a < 3; ++a) {
				p.soleilDir[a] = g.s.soleilDir[a];
				p.soleilE[a] = g.s.sunColor[a] * g.s.soleilE;
				p.zenith[a] = g.s.cielZenith[a];
				p.horizon[a] = g.s.cielHorizon[a];
			}
			p.cielIntensite = g.s.cielIntensite;
			p.cosSoleil = g.s.sunCosHalfAngle; // (03/12/2026) le type de ciel
			p.offCiel = 0;
			p.cielW = p.cielH = 0;
			if (nCiel > 0u) {
				p.offCiel = p.nSources * 4;
				p.cielW = g.s.cielW;
				p.cielH = g.s.cielH;
				for (usize i = 0; i < nCiel; ++i)
					pushed(g.s.cielTable[i * 3], g.s.cielTable[i * 3 + 1], g.s.cielTable[i * 3 + 2], 0.f);
			}
			return true;
		}

		bool NkTcFinaliserSommes(const NkTcCamera &cam, const NkTcSettings &r, const char *png, const float32 *o4,
								 int32 spp, float64 msRender, uint64 rays, NkTcStats *stats) {
			if (!G().isReady || !o4)
				return false;
			const usize n = (usize)cam.L * (usize)cam.H;
			NkBuffers tb;
			InitTampons(tb, cam.L, cam.H);
			for (usize i = 0; i < n; ++i) {
				for (int32 k = 0; k < 3; ++k) {
					tb.sum[i * 3 + (usize)k] = o4[i * 4 + (usize)k];
					tb.alb[i * 3 + (usize)k] = o4[(n + i) * 4 + (usize)k];
					tb.nrm[i * 3 + (usize)k] = o4[(2 * n + i) * 4 + (usize)k];
				}
				tb.z[i] = o4[(3 * n + i) * 4];
				tb.luminance2[i] = o4[(3 * n + i) * 4 + 1];
				// (13/11) la part directe (.w des trois premieres sections), le nombre d'echantillons du pixel et le
				// carre de la luminance indirecte (quatrieme section, z et w) -- 0 dans les nuanceurs d'avant
				tb.dir[i * 3] = o4[i * 4 + 3];
				tb.dir[i * 3 + 1] = o4[(n + i) * 4 + 3];
				tb.dir[i * 3 + 2] = o4[(2 * n + i) * 4 + 3];
				tb.nb[i] = o4[(3 * n + i) * 4 + 2];
				tb.li2[i] = o4[(3 * n + i) * 4 + 3];
			}
			tb.spp = spp;
			gNonFinis = 0;
			gNodes = 0;
			gTriangles = 0;
			return Finaliser(cam, r, png, tb, msRender, rays, "carte graphique", stats);
		}

		bool NkTcFinaliserSommesRGBA(const NkTcCamera &cam, const NkTcSettings &r, const float32 *o4, int32 spp,
									 uint8 *rgba) {
			if (!rgba)
				return false;
			// la vue progressive n'a pas de suite d'images : jamais d'historique temporel ici
			NkTcSettings rv = r;
			rv.temporel = 0.f;
			gRgbaOutput = rgba;
			const bool ok = NkTcFinaliserSommes(cam, rv, nullptr, o4, spp, 0.0, 0, nullptr);
			gRgbaOutput = nullptr;
			return ok;
		}

		void NkTcForgetHistory() {
			FinishBackgroundEnd(); // (24/11/2026, film-final-maison) une liste neuve : la fin d'image en fond de
								   // l'ancienne est finie
			Hist().valid = false;
			Hist().images = 0;
			HistAfter().valid = false; // (14/12/2026, rendu-film-propre) l'historique d'apres le debruiteur aussi
			HistAfter().images = 0;
		}

		void NkTcWaitWrites() {
			FinishBackgroundEnd(); // (24/11/2026, film-final-maison) appelee a la fin de la liste (NkRenduRealiste)
		}

		// (17/11/2026) LE BANC DE LA REPROJECTION, sans scene ni carte : un sol y = 0 texture (couleur f du point), vu
		// en biais par une camera A puis par une camera B deplacee de 30 cm ; dans l'image A seulement, un plateau a
		// 0,5 m cache une partie du sol. Les sommes de A sont l'historique de B (B : la meme texture, juste). Verdicts
		// : la couleur MOYENNE de l'historique recu par un pixel de B est celle du point qu'il voit (ecart < 2 %) ; au
		// moins 90 % des pixels de sol vus par les deux recoivent un historique ; AUCUN pixel du sol cache en A n'en
		// recoit. NK_TRACEUR_TEMPOREL_MUTATION=1 (le meme pixel, sans reprojection) : l'ecart depasse 2 %.
		int32 NkTcTemporalBench() {
			auto texture = [](NkTracerV3 X) -> float32 {
				// Texture de la scène d'essai.
				return 1.f + 0.5f * math::NkSin(4.f * X.x) * math::NkSin(4.f * X.z);
			};
			// le premier impact d'un rayon : le plateau (x 0,4..1,0 ; z -0,3..0,3 ; y 0,5) si `plateau`, sinon le sol
			auto impact = [](NkTracerV3 o, NkTracerV3 d, bool tray, float32 &t, bool &onTray) -> bool {
				onTray = false;
				if (d.y >= -1e-6f)
					return false;
				if (tray) {
					const float32 tp = (0.5f - o.y) / d.y;
					const NkTracerV3 P = o + d * tp;
					if (tp > 0.f && P.x >= 0.4f && P.x <= 1.f && P.z >= -0.3f && P.z <= 0.3f) {
						t = tp;
						onTray = true;
						return true;
					}
				}
				t = -o.y / d.y;
				return t > 0.f;
			};
			auto fill = [&](const NkTcCamera &cam, bool tray, NkBuffers &tb) {
				InitTampons(tb, cam.L, cam.H);
				const NkTracerCameraFrame c = Frame(cam);
				const float32 nbE = 4.f; // quatre echantillons « parfaits » par pixel
				for (int32 y = 0; y < cam.H; ++y)
					for (int32 x = 0; x < cam.L; ++x) {
						const usize i = (usize)y * (usize)cam.L + (usize)x;
						const NkTracerV3 d = PixelRadius(c, (float32)x, (float32)y);
						float32 t = 0.f;
						bool overP = false;
						tb.nb[i] = nbE;
						if (!impact(c.eye, d, tray, t, overP)) {
							tb.z[i] = 1e4f * nbE;
							continue;
						}
						const float32 f = overP ? 3.f : texture(c.eye + d * t);
						for (int32 k = 0; k < 3; ++k) {
							tb.sum[i * 3 + (usize)k] = f * nbE;
							tb.alb[i * 3 + (usize)k] = 0.5f * nbE;
						}
						tb.nrm[i * 3 + 1] = nbE;
						tb.z[i] = t * nbE;
						tb.luminance2[i] = f * f * nbE;
					}
				tb.spp = 4;
			};
			NkTcCamera a, b;
			a.L = b.L = 200;
			a.H = b.H = 150;
			a.focaleMM = b.focaleMM = 35.f;
			a.eye[0] = 0.f, a.eye[1] = 3.f, a.eye[2] = 4.f;
			a.target[0] = 0.4f, a.target[1] = 0.f, a.target[2] = 0.f;
			b.eye[0] = 0.3f, b.eye[1] = 3.f, b.eye[2] = 3.85f;
			b.target[0] = 0.6f, b.target[1] = 0.f, b.target[2] = 0.f;
			NkBuffers ha, cb;
			fill(a, true, ha);
			fill(b, false, cb);
			const NkBuffers before = cb;
			static const char *sMut = env::GetEnvVar("NK_TRACEUR_TEMPOREL_MUTATION");
			const bool mutation = sMut && sMut[0] == '1';
			const NkTemporalSummary bil = BlendHistory(b, ha, a, 0.8f, mutation, cb);
			// le verdict, pixel par pixel de B
			const NkTracerCameraFrame rb = Frame(b), ra = Frame(a);
			float64 deviation = 0.0;
			int32 nRecus = 0, nCommuns = 0, nCommunsRecus = 0, nCachesRecus = 0, nCaches = 0;
			for (int32 y = 0; y < b.H; ++y)
				for (int32 x = 0; x < b.L; ++x) {
					const usize i = (usize)y * (usize)b.L + (usize)x;
					const NkTracerV3 d = PixelRadius(rb, (float32)x, (float32)y);
					float32 t = 0.f;
					bool overP = false;
					if (!impact(rb.eye, d, false, t, overP))
						continue;
					const NkTracerV3 X = rb.eye + d * t;
					// vu par A ? dans son champ, et le plateau devant ?
					const NkTracerV3 v = X - ra.eye;
					const float32 zf = Dot(v, ra.fw);
					const float32 u = Dot(v, ra.rt) / (zf * ra.th * ra.asp), w = Dot(v, ra.up) / (zf * ra.th);
					const bool insideA = zf > 0.f && u > -0.98f && u < 0.98f && w > -0.98f && w < 0.98f;
					float32 ta = 0.f;
					bool cacheA = false;
					(void)impact(ra.eye, Norm(v), true, ta, cacheA);
					const float32 recu = cb.nb[i] - before.nb[i];
					if (insideA && cacheA) {
						// une marge de DEUX pixels de A autour du bord du plateau : le filtre bilineaire porte a un
						// pixel, l'arrondi de la reprojection a un de plus. (17/11, 1re course : marge d'un pixel, 3 cm
						// : 3 pixels sur 161 de ce liseré recevaient leur voisin du sol, a moins d'un pixel du bord.)
						const float32 margin = 2.f * (2.f * ra.th / (float32)a.H) * ta;
						const NkTracerV3 P = ra.eye + Norm(v) * ta;
						if (P.x > 0.4f + margin && P.x < 1.f - margin && P.z > -0.3f + margin && P.z < 0.3f - margin) {
							++nCaches;
							if (recu > 0.f)
								++nCachesRecus;
						}
						continue;
					}
					if (!insideA)
						continue;
					++nCommuns;
					if (recu <= 0.f)
						continue;
					++nCommunsRecus;
					const float32 fh = (cb.sum[i * 3 + 1] - before.sum[i * 3 + 1]) / recu;
					const float32 f = texture(X);
					deviation += (float64)(Abs(fh - f) / f);
					++nRecus;
				}
			const float32 ecMoy = nRecus > 0 ? (float32)(deviation / (float64)nRecus) : 1.f;
			const float32 part = nCommuns > 0 ? (float32)nCommunsRecus / (float32)nCommuns : 0.f;
			const bool ok = ecMoy < 0.02f && part >= 0.9f && nCachesRecus == 0 && nCaches > 100;
			NkPrintfOutput(
				"[banc-temporel] ecart de texture %.4f (< 0,02) ; %.1f %% des pixels communs recoivent (>= 90 %%) ; "
				"%d / %d pixels caches en A recoivent (0) ; gain x%.2f%s : %s\n",
				(double)ecMoy, (double)(100.f * part), (int)nCachesRecus, (int)nCaches, (double)bil.gain,
				mutation ? " (MUTATION)" : "", ok ? "VERT" : "ROUGE");
			return ok ? 0 : 1;
		}

	} // namespace renderer
} // namespace nkentseu
