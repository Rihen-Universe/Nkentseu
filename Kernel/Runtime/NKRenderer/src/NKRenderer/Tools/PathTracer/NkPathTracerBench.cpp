/**
 * @file NkPathTracerBench.cpp
 * @brief Traceur de chemins : le banc de justesse, sans scène externe.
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

		// =====================================================================
		//  LE BANC DE JUSTESSE (sans scene externe)
		// =====================================================================

		namespace pt_interne {
			// sphere (icosaedre subdivise) de rayon R au centre c, normales sortantes
			void AddSphere(NkScArchviz &s, const float32 *c, float32 R, int32 mat, int32 subdiv) {
				const float32 t = (1.f + math::NkSqrt(5.f)) * 0.5f;
				NkVector<NkTracerV3> v;
				const float32 base[12][3] = {{-1, t, 0},  {1, t, 0},  {-1, -t, 0}, {1, -t, 0}, {0, -1, t},	{0, 1, t},
											 {0, -1, -t}, {0, 1, -t}, {t, 0, -1},  {t, 0, 1},  {-t, 0, -1}, {-t, 0, 1}};
				for (int32 i = 0; i < 12; ++i)
					v.PushBack(Norm(Mk(base[i][0], base[i][1], base[i][2])));
				NkVector<int32> f;
				const int32 F[20][3] = {{0, 11, 5}, {0, 5, 1},	{0, 1, 7},	 {0, 7, 10}, {0, 10, 11},
										{1, 5, 9},	{5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
										{3, 9, 4},	{3, 4, 2},	{3, 2, 6},	 {3, 6, 8},	 {3, 8, 9},
										{4, 9, 5},	{2, 4, 11}, {6, 2, 10},	 {8, 6, 7},	 {9, 8, 1}};
				for (int32 i = 0; i < 20; ++i)
					for (int32 k = 0; k < 3; ++k)
						f.PushBack(F[i][k]);
				for (int32 sd = 0; sd < subdiv; ++sd) {
					NkVector<int32> f2;
					for (usize i = 0; i < f.Size(); i += 3) {
						const int32 a = f[i], b = f[i + 1], cc = f[i + 2];
						const int32 ab = (int32)v.Size();
						v.PushBack(Norm((v[(usize)a] + v[(usize)b]) * 0.5f));
						const int32 bc = (int32)v.Size();
						v.PushBack(Norm((v[(usize)b] + v[(usize)cc]) * 0.5f));
						const int32 ca = (int32)v.Size();
						v.PushBack(Norm((v[(usize)cc] + v[(usize)a]) * 0.5f));
						const int32 q[12] = {a, ab, ca, b, bc, ab, cc, ca, bc, ab, bc, ca};
						for (int32 k = 0; k < 12; ++k)
							f2.PushBack(q[k]);
					}
					f = f2;
				}
				for (usize i = 0; i < f.Size(); i += 3) {
					const uint32 b0 = (uint32)(s.P.Size() / 3);
					for (int32 k = 0; k < 3; ++k) {
						const NkTracerV3 n = v[(usize)f[i + (usize)k]];
						s.P.PushBack(c[0] + n.x * R);
						s.P.PushBack(c[1] + n.y * R);
						s.P.PushBack(c[2] + n.z * R);
						s.N.PushBack(n.x);
						s.N.PushBack(n.y);
						s.N.PushBack(n.z);
						s.UV.PushBack(0.f);
						s.UV.PushBack(0.f);
					}
					s.sorting.PushBack(b0);
					s.sorting.PushBack(b0 + 1u);
					s.sorting.PushBack(b0 + 2u);
					s.triMat.PushBack(mat);
				}
			}

			// moyenne de la radiance (non tonalisee) sur les pixels du centre (carre de cote 1/5)
			float32 CenterMean(const NkBuffers &tb, int32 L, int32 H) {
				float64 s = 0.0;
				int32 n = 0;
				for (int32 y = H * 2 / 5; y < H * 3 / 5; ++y)
					for (int32 x = L * 2 / 5; x < L * 3 / 5; ++x) {
						const usize p = (usize)y * (usize)L + (usize)x;
						s += Luminance(Mk(tb.sum[p * 3], tb.sum[p * 3 + 1], tb.sum[p * 3 + 2])) / (float32)tb.spp;
						++n;
					}
				return (float32)(s / (float64)(n > 0 ? n : 1));
			}

			float32 Furnace(bool verre, bool mutation, int32 spp) {
				NkTracerScene &g = G();
				NkScArchviz s;
				NkScMateriau m;
				m.color[0] = m.color[1] = m.color[2] = 0.8f;
				m.rugosite = 1.f;
				if (verre) {
					m.color[0] = m.color[1] = m.color[2] = 1.f;
					m.transmission = 1.f;
				}
				s.mats.PushBack(m);
				const float32 c[3] = {0.f, 0.f, 0.f};
				AddSphere(s, c, 1.f, 0, 3);
				s.cielZenith[0] = s.cielZenith[1] = s.cielZenith[2] = 1.f;
				s.cielHorizon[0] = s.cielHorizon[1] = s.cielHorizon[2] = 1.f;
				s.cielIntensite = 1.f;
				s.soleilE = 0.f;
				g.s = s;
				g.benchMutation = mutation;
				PrepareInternal(g, nullptr);
				NkTcCamera cam;
				cam.eye[0] = 0.f;
				cam.eye[1] = 0.f;
				cam.eye[2] = 4.f;
				cam.target[0] = cam.target[1] = cam.target[2] = 0.f;
				cam.focaleMM = 50.f;
				cam.L = cam.H = 64;
				NkTcSettings r;
				r.ecretage = 1e9f;
				r.rebonds = 32;
				NkBuffers tb;
				InitTampons(tb, cam.L, cam.H);
				uint64 ry = 0;
				Passe(g, cam, r, tb, spp, 7, ry);
				g.benchMutation = false;
				return CenterMean(tb, cam.L, cam.H);
			}

			// (10/11/2026) FOUR BLANC DU VERNIS : la sphere lambertienne BLANCHE vernie (poids `vernis`, paillettes
			// `paill`) sous le ciel uniforme ; la moyenne sur presque tout le disque (les bords portent le
			// Fresnel). Une base blanche rend deja presque tout : le vernis n'a rien a ajouter s'il retire a
			// la base ce qu'il renvoie, et tout son albedo (~0,05) s'il ne le retire pas.
			float32 FurnaceVernis(float32 vernis, float32 paill, bool mutation, int32 spp) {
				NkTracerScene &g = G();
				NkScArchviz s;
				NkScMateriau m;
				m.color[0] = m.color[1] = m.color[2] = 1.f;
				m.rugosite = 1.f;
				m.vernis = vernis;
				m.vernisRug = 0.03f;
				m.paillettes = paill;
				m.flakeDensity =
					NkCpDensityFromSize(0.02f); // des paillettes de 2 cm : plusieurs par pixel du banc
				s.mats.PushBack(m);
				const float32 c[3] = {0.f, 0.f, 0.f};
				AddSphere(s, c, 1.f, 0, 4);
				s.cielZenith[0] = s.cielZenith[1] = s.cielZenith[2] = 1.f;
				s.cielHorizon[0] = s.cielHorizon[1] = s.cielHorizon[2] = 1.f;
				s.cielIntensite = 1.f;
				s.soleilE = 0.f;
				g.s = s;
				g.mutationVernis = mutation;
				PrepareInternal(g, nullptr);
				NkTcCamera cam;
				cam.eye[0] = 0.f;
				cam.eye[1] = 0.f;
				cam.eye[2] = 4.f;
				cam.target[0] = cam.target[1] = cam.target[2] = 0.f;
				cam.focaleMM = 50.f; // demi-angle vertical : tan = 0,36 ; la sphere : tan = 0,258 -> 22,9 px
				cam.L = cam.H = 64;
				NkTcSettings r;
				r.ecretage = 1e9f;
				r.rebonds = 32;
				NkBuffers tb;
				InitTampons(tb, cam.L, cam.H);
				uint64 ry = 0;
				Passe(g, cam, r, tb, spp, 11, ry);
				g.mutationVernis = false;
				float64 som = 0.0;
				int32 n = 0;
				for (int32 y = 0; y < cam.H; ++y)
					for (int32 x = 0; x < cam.L; ++x) {
						const float32 dx = (float32)x + 0.5f - 32.f, dy = (float32)y + 0.5f - 32.f;
						if (dx * dx + dy * dy > 21.5f * 21.5f)
							continue;
						const usize p = (usize)y * (usize)cam.L + (usize)x;
						som += Luminance(Mk(tb.sum[p * 3], tb.sum[p * 3 + 1], tb.sum[p * 3 + 2])) / (float32)tb.spp;
						++n;
					}
				return (float32)(som / (float64)(n > 0 ? n : 1));
			}

			// (10/11/2026) LE MODE ARGILE : la sphere d'une matiere sous le ciel uniforme ET une source ponctuelle ;
			// les sommes de l'image (L x H x 3) dans `out`
			void SphereArgile(const NkScMateriau &m, bool argile, NkVector<float32> &out) {
				NkTracerScene &g = G();
				NkScArchviz s;
				s.mats.PushBack(m);
				const float32 c[3] = {0.f, 0.f, 0.f};
				AddSphere(s, c, 1.f, 0, 3);
				s.cielZenith[0] = s.cielZenith[1] = s.cielZenith[2] = 1.f;
				s.cielHorizon[0] = s.cielHorizon[1] = s.cielHorizon[2] = 0.6f;
				s.cielIntensite = 1.f;
				s.soleilE = 0.f;
				NkScSource q;
				q.p[0] = 2.f;
				q.p[1] = 3.f;
				q.p[2] = 3.f;
				q.intensite = 4.f;
				q.puissance = 4.f * 4.f * kPi;
				q.radius = 0.05f;
				s.sources.PushBack(q);
				g.s = s;
				PrepareInternal(g, nullptr);
				NkTcCamera cam;
				cam.eye[0] = 0.f;
				cam.eye[1] = 0.5f;
				cam.eye[2] = 4.f;
				cam.target[0] = cam.target[1] = cam.target[2] = 0.f;
				cam.focaleMM = 50.f;
				cam.L = cam.H = 32;
				NkTcSettings r;
				r.ecretage = 1e9f;
				r.rebonds = 4;
				r.argile = argile;
				NkBuffers tb;
				InitTampons(tb, cam.L, cam.H);
				uint64 ry = 0;
				Passe(g, cam, r, tb, 16, 13, ry);
				out = tb.sum;
			}

			float32 PointOnPlane(int32 spp) {
				// plan lambertien (albedo 0,5) a y = 0, source ponctuelle P = 1 a h = 2 m : E = P/(4 pi h^2)
				NkTracerScene &g = G();
				NkScArchviz s;
				NkScMateriau m;
				m.color[0] = m.color[1] = m.color[2] = 0.5f;
				m.rugosite = 1.f;
				s.mats.PushBack(m);
				const float32 h = 50.f;
				const float32 c4[4][3] = {{-h, 0.f, -h}, {h, 0.f, -h}, {h, 0.f, h}, {-h, 0.f, h}};
				const int32 ord[6] = {0, 2, 1, 0, 3, 2};
				for (int32 t2 = 0; t2 < 2; ++t2) {
					const uint32 b0 = (uint32)(s.P.Size() / 3);
					for (int32 j = 0; j < 3; ++j) {
						for (int32 a = 0; a < 3; ++a)
							s.P.PushBack(c4[ord[t2 * 3 + j]][a]);
						s.N.PushBack(0.f);
						s.N.PushBack(1.f);
						s.N.PushBack(0.f);
						s.UV.PushBack(0.f);
						s.UV.PushBack(0.f);
					}
					s.sorting.PushBack(b0);
					s.sorting.PushBack(b0 + 1u);
					s.sorting.PushBack(b0 + 2u);
					s.triMat.PushBack(0);
				}
				NkScSource q;
				q.p[0] = 0.f;
				q.p[1] = 2.f;
				q.p[2] = 0.f;
				q.radius = 0.001f;
				q.puissance = 1.f;
				q.intensite = 1.f / (4.f * kPi);
				s.sources.PushBack(q);
				s.cielIntensite = 0.f;
				s.soleilE = 0.f;
				g.s = s;
				PrepareInternal(g, nullptr);
				NkTcCamera cam;
				cam.eye[0] = 0.f;
				cam.eye[1] = 1.f;
				cam.eye[2] = 0.001f;
				cam.target[0] = 0.f;
				cam.target[1] = 0.f;
				cam.target[2] = 0.f;
				cam.focaleMM = 400.f; // tout petit champ : le pixel central voit le pied de la source
				cam.L = cam.H = 16;
				NkTcSettings r;
				r.rebonds = 1;
				r.ecretage = 1e9f;
				NkBuffers tb;
				InitTampons(tb, cam.L, cam.H);
				uint64 ry = 0;
				Passe(g, cam, r, tb, spp, 3, ry);
				return CenterMean(tb, cam.L, cam.H);
			}

			// (28/12/2026) LE FOUR BLANC A PLUSIEURS REBONDS, PAR MODELE DE MATIERE. Les fours d'au-dessus
			// regardent une sphere seule (convexe : une seule rencontre) ; ils ne disent rien d'un gain d'energie qui
			// s'accumulerait de rebond en rebond. Ici, sous un ciel uniforme de radiance 1 et sans soleil, une matiere
			// sans absorption (couleur 1) ne peut rendre PLUS que 1, quelle que soit la forme et quel que soit le
			// nombre de rebonds ; et la radiance ne peut que monter avec les rebonds (chaque rebond ajoute une part
			// positive). `creux` : trois spheres qui se touchent (les chemins rebondissent de l'une a l'autre) ; sinon
			// la sphere seule.
			float32 FurnaceCase(const NkScMateriau &m, bool recess, int32 rebonds, bool mutation, int32 spp) {
				NkTracerScene &g = G();
				NkScArchviz s;
				s.mats.PushBack(m);
				if (recess) {
					const float32 c0[3] = {-0.9f, 0.f, 0.f}, c1[3] = {0.9f, 0.f, 0.f}, c2[3] = {0.f, 0.f, -1.2f};
					AddSphere(s, c0, 1.f, 0, 5); // 20 480 triangles par sphere
					AddSphere(s, c1, 1.f, 0, 5); // 20 480 triangles par sphere
					AddSphere(s, c2, 1.f, 0, 5);
				} else {
					const float32 c[3] = {0.f, 0.f, 0.f};
					AddSphere(s, c, 1.f, 0, 3);
				}
				s.cielZenith[0] = s.cielZenith[1] = s.cielZenith[2] = 1.f;
				s.cielHorizon[0] = s.cielHorizon[1] = s.cielHorizon[2] = 1.f;
				s.cielIntensite = 1.f;
				s.soleilE = 0.f;
				g.s = s;
				g.benchMutation = mutation;
				PrepareInternal(g, nullptr);
				NkTcCamera cam;
				cam.eye[0] = 0.f;
				cam.eye[1] = 0.f;
				cam.eye[2] = 4.f;
				cam.target[0] = cam.target[1] = cam.target[2] = 0.f;
				cam.focaleMM = 50.f;
				cam.L = cam.H = 64;
				NkTcSettings r;
				r.ecretage = 1e9f;
				r.regulariser = false;
				r.rebonds = rebonds;
				NkBuffers tb;
				InitTampons(tb, cam.L, cam.H);
				uint64 ry = 0;
				Passe(g, cam, r, tb, spp, 7, ry);
				g.benchMutation = false;
				return CenterMean(tb, cam.L, cam.H);
			}

			// Rend le nombre d'echecs. Criteres, ecrits avant la mesure : (a) aucun cas sans absorption ne depasse 1,01
			// ; (b) de 8 a 24 puis 64 rebonds la radiance ne baisse pas (a 0,005 pres, meme graine) ; (c) le diffus
			// d'albedo 0,8 seul rend 0,8 a 4 % (la couche speculaire dielectrique). Contre-epreuve
			// NK_FOUR_BLANC_MUTATION=1 : Lambert sans 1/pi (benchMutation), les cas diffus doivent depasser 1,01 et le
			// banc rougir.
			int32 FurnaceBounces() {
				const char *mv = env::GetEnvVar("NK_FOUR_BLANC_MUTATION");
				const bool mutation = mv != nullptr && mv[0] == '1';

				struct Case {
						const char *name;
						float32 albedo, rugosite, metal, vernis, lustre, paillettes,
							minimum; // minimum : le plancher de conservation (0 : aucun)
				};

				const Case cases[] = {
					{"diffus", 1.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.95f},
					{"dielectrique brillant (rugosite 0,2)", 1.f, 0.2f, 0.f, 0.f, 0.f, 0.f, 0.95f},
					{"metal poli (rugosite 0,1)", 1.f, 0.1f, 1.f, 0.f, 0.f, 0.f, 0.95f},
					{"metal satine (rugosite 0,5)", 1.f, 0.5f, 1.f, 0.f, 0.f, 0.f, 0.95f},
					{"metal mat (rugosite 1)", 1.f, 1.f, 1.f, 0.f, 0.f, 0.f, 0.95f},
					{"couche de vernis sur blanc", 1.f, 1.f, 0.f, 1.f, 0.f, 0.f, 0.95f},
					{"vernis et paillettes 0,5", 1.f, 1.f, 0.f, 1.f, 0.f, 0.5f, 0.f},
					{"lustre des fibres 1", 1.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f},
				};
				const int32 bounces[3] = {8, 24, 64};
				int32 failures = 0;
				for (const Case &k : cases) {
					NkScMateriau m;
					m.color[0] = m.color[1] = m.color[2] = k.albedo;
					m.rugosite = k.rugosite;
					m.metal = k.metal;
					m.vernis = k.vernis;
					m.vernisRug = 0.03f;
					m.lustre = k.lustre;
					m.paillettes = k.paillettes;
					m.flakeDensity = NkCpDensityFromSize(0.02f);
					const float32 alone = FurnaceCase(m, false, 24, mutation, 64);
					float32 v[3] = {0.f, 0.f, 0.f};
					for (int32 i = 0; i < 3; ++i)
						v[i] = FurnaceCase(m, true, bounces[i], mutation,
										   256); // 256 : a 64, quelques chemins longs du vernis (lobe etroit) portaient
												 // 4 % a eux seuls (1,042 ; 1,004 a 256)
					const bool noGain = alone >= k.minimum && v[2] >= k.minimum && alone <= 1.01f && v[0] <= 1.01f &&
										v[1] <= 1.01f && v[2] <= 1.01f;
					const bool rising = v[1] >= v[0] - 0.005f && v[2] >= v[1] - 0.005f;
					if (!noGain || !rising)
						++failures;
					NkPrintfOutput("[traceur] BANC four blanc a rebonds, %s : sphere seule %.4f ; creux a 8 / 24 / 64 "
								   "rebonds %.4f / %.4f / %.4f "
								   "(jamais plus de 1,01, jamais en baisse, plancher %.2f) %s\n",
								   k.name, (double)alone, (double)v[0], (double)v[1], (double)v[2], (double)k.minimum,
								   (noGain && rising) ? "VERT" : "ROUGE");
				}
				{
					NkScMateriau m;
					m.color[0] = m.color[1] = m.color[2] = 0.8f;
					m.rugosite = 1.f;
					const float32 alone = FurnaceCase(m, false, 24, mutation, 64);
					const bool ok = Abs(alone - 0.8f) < 0.032f;
					if (!ok)
						++failures;
					NkPrintfOutput("[traceur] BANC four blanc a rebonds, diffus d'albedo 0,8 : sphere seule %.4f "
								   "(attendu 0,8 a 4 %%) %s\n",
								   (double)alone, ok ? "VERT" : "ROUGE");
				}
				if (mutation)
					NkPrintfOutput("[traceur] BANC four blanc a rebonds : CONTRE-EPREUVE NK_FOUR_BLANC_MUTATION=1 "
								   "(Lambert sans 1/pi), %d echec(s) "
								   "%s\n",
								   (int)failures, failures > 0 ? "(le banc voit la faute)" : "(LE BANC NE VOIT RIEN)");
				return failures;
			}
		} // namespace pt_interne

		int32 NkTcBench() {
			int32 failures = 0;
			// (1) FOUR BLANC : sphere lambertienne d'albedo 0,8 sous un ciel uniforme de radiance 1 -> 0,8
			const float32 f1 = Furnace(false, false, 64);
			// tolerance 4 % : la couche speculaire dielectrique (F0 = 0,04) prend et rend quelques pourcents
			const bool ok1 = Abs(f1 - 0.8f) < 0.032f;
			// contre-epreuve : Lambert sans 1/pi -> 0,8 pi
			const float32 f1m = Furnace(false, true, 16);
			const bool ok1m = Abs(f1m - 0.8f) > 0.5f;
			// (2) FOUR BLANC DU VERRE : sphere de verre (sans absorption) -> 1
			const float32 f2 = Furnace(true, false, 256);
			const bool ok2 = Abs(f2 - 1.f) < 0.03f;
			// (3) SOURCE PONCTUELLE : E = P/(4 pi h^2) = 1/(16 pi) ; L = albedo E / pi
			const float32 f3 = PointOnPlane(64);
			const float32 att3 = 0.5f * (1.f / (16.f * kPi)) / kPi;
			const bool ok3 = Abs(f3 / att3 - 1.f) < 0.05f; // 5 % : meme couche speculaire
			if (!ok1)
				++failures;
			if (!ok1m)
				++failures;
			if (!ok2)
				++failures;
			if (!ok3)
				++failures;
			// (4) (10/11) FOUR BLANC DU VERNIS : la couche rend ce qu'elle prend a la base blanche. Rapport
			// vernie / nue attendu 1 a 1,5 % (la base blanche renvoie ~0,98) ; sans l'attenuation de la base
			// (contre-epreuve) : + l'albedo du vernis, ~5 %. LES PAILLETTES (quantite 0,5, celle de l'archviz)
			// ne creent pas d'energie ; elles en perdent un peu (les directions de la base inclinee qui passent
			// sous la surface, comme une normale inclinee dans Cycles) : rapport entre 0,93 et 1,01.
			const float32 fn = FurnaceVernis(0.f, 0.f, false, 64);
			const float32 fv = FurnaceVernis(1.f, 0.f, false, 64);
			const float32 fvm = FurnaceVernis(1.f, 0.f, true, 64);
			const float32 fp = FurnaceVernis(1.f, 0.5f, false, 64);
			const float32 rv = fv / Max(1e-6f, fn), rvm = fvm / Max(1e-6f, fn), rp = fp / Max(1e-6f, fv);
			const bool ok4 = rv > 0.985f && rv < 1.015f;
			const bool ok4m = rvm > 1.03f;
			const bool ok5 = rp > 0.93f && rp < 1.01f;
			if (!ok4)
				++failures;
			if (!ok4m)
				++failures;
			if (!ok5)
				++failures;
			NkPrintfOutput(
				"[traceur] BANC four blanc du vernis : nue %.4f, vernie %.4f, rapport %.4f (attendu 1 a 1,5 %%) %s\n",
				(double)fn, (double)fv, (double)rv, ok4 ? "VERT" : "ROUGE");
			NkPrintfOutput("[traceur] BANC contre-epreuve (base non attenuee) : rapport %.4f (doit depasser 1,03) %s\n",
						   (double)rvm, ok4m ? "VERT (le banc voit la faute)" : "ROUGE (le banc ne voit rien)");
			NkPrintfOutput(
				"[traceur] BANC paillettes 0,5 : %.4f / vernie %.4f, rapport %.4f (attendu 0,93 a 1,01) %s\n",
				(double)fp, (double)fv, (double)rp, ok5 ? "VERT" : "ROUGE");
			// (6) (10/11) LE MODE ARGILE : une matiere rouge, metallique, vernie, a paillettes et a carte, en argile,
			// rend EXACTEMENT la sphere blanche mate (0,8 ; 0,6) du mode normal (la classe ignoree, la lumiere la meme)
			// ; contre-epreuve : la meme matiere en mode normal s'en ecarte.
			{
				NkScMateriau red;
				red.color[0] = 0.7f;
				red.color[1] = 0.05f;
				red.color[2] = 0.04f;
				red.rugosite = 0.15f;
				red.metal = 0.6f;
				red.vernis = 1.f;
				red.paillettes = 0.5f;
				red.className = NK_MaterialClass_Wood;
				NkScMateriau white;
				white.color[0] = white.color[1] = white.color[2] = kArgileAlbedo;
				white.rugosite = kArgileRug;
				NkVector<float32> ia, ib, ic;
				SphereArgile(red, true, ia);
				SphereArgile(white, false, ib);
				SphereArgile(red, false, ic);
				float32 dmax = 0.f;
				float64 sb = 0.0, dc = 0.0;
				for (usize i = 0; i < ia.Size() && i < ib.Size() && i < ic.Size(); ++i) {
					dmax = Max(dmax, Abs(ia[i] - ib[i]));
					sb += (float64)ib[i];
					dc += (float64)Abs(ic[i] - ib[i]);
				}
				const float64 normalDeviation = sb > 0.0 ? dc / sb : 0.0;
				const bool ok6 = !ia.Empty() && dmax < 1e-4f;
				const bool ok6m = normalDeviation > 0.05;
				if (!ok6)
					++failures;
				if (!ok6m)
					++failures;
				NkPrintfOutput("[traceur] BANC argile : matiere rouge vernie a paillettes en argile contre blanc mat "
							   "en mode normal, "
							   "ecart max %.2e (attendu 0) %s\n",
							   (double)dmax, ok6 ? "VERT" : "ROUGE");
				NkPrintfOutput("[traceur] BANC contre-epreuve (la meme matiere en mode normal) : ecart relatif %.3f "
							   "(doit depasser 0,05) %s\n",
							   normalDeviation,
							   ok6m ? "VERT (le banc voit la difference)" : "ROUGE (le banc ne voit rien)");
			}
			NkPrintfOutput("[traceur] BANC four blanc lambertien : %.4f (attendu 0,8 a 4 %%) %s\n", (double)f1,
						   ok1 ? "VERT" : "ROUGE");
			NkPrintfOutput("[traceur] BANC contre-epreuve (Lambert sans 1/pi) : %.4f (doit s'ecarter de 0,8) %s\n",
						   (double)f1m, ok1m ? "VERT (le banc voit la faute)" : "ROUGE (le banc ne voit rien)");
			NkPrintfOutput("[traceur] BANC four blanc du verre : %.4f (attendu 1 a 3 %%) %s\n", (double)f2,
						   ok2 ? "VERT" : "ROUGE");
			NkPrintfOutput("[traceur] BANC source ponctuelle sur plan : %.6f (attendu %.6f a 5 %%) %s\n", (double)f3,
						   (double)att3, ok3 ? "VERT" : "ROUGE");
			failures += FurnaceBounces(); // (28/12/2026) le four blanc a plusieurs rebonds, par modele de matiere
			NkPrintfOutput("[traceur] BANC : %d echec(s)\n", (int)failures);
			NkFflush(NkStdStream::NK_StdStream_Output);
			G().isReady = false;
			return failures;
		}

	} // namespace renderer
} // namespace nkentseu
