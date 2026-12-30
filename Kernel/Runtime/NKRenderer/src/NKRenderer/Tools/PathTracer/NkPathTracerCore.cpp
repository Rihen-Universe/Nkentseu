/**
 * @file NkPathTracerCore.cpp
 * @brief Le traceur de chemins (voir l'en-tete). Aucune bibliotheque standard.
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

		// (19/11/2026) le dossier des cartes de la derniere preparation (NkTcSetLights le compare)
		static char sPreparedFolder[600] = {0};
		static bool sPreparedFolderNull = true;

		bool NkTcPrepare(const NkScArchviz &s, const char *mapsFolder, NkTcStats *stats) {
			const NkElapsedTime t0 = NkChrono::Now();
			NkTracerScene &g = G();
			g.s = s;
			const bool ok = PrepareInternal(g, mapsFolder);
			sPreparedFolderNull = mapsFolder == nullptr; //
			NkSnprintf(sPreparedFolder, sizeof(sPreparedFolder), "%s", mapsFolder ? mapsFolder : "");
			if (stats) {
				stats->msPreparation = (NkChrono::Now() - t0).ToMilliseconds();
				stats->fils = (int32)threading::NkThreadPool::GetGlobal().GetNumWorkers();
			}
			NkPrintfOutput("[traceur] PREPARE : %u triangles, %u noeuds de BVH, %u sources, %.0f ms\n",
						   (unsigned)g.tris.Size(), (unsigned)g.nodes.Size(), (unsigned)g.s.sources.Size(),
						   (NkChrono::Now() - t0).ToMilliseconds());
			return ok;
		}

		// (19/11/2026) LES SEULES LUMIERES (critere L, Tests\temps_reel_realiste\listes\
		// critere_l_lumieres_seules.txt). La comparaison est octet pour octet : deux octets egaux ne cachent jamais
		// deux valeurs differentes ; un octet de bourrage ou de fin de chaine different ne fait que refuser
		// (NkTcPrepare suit).
		template <typename T> static bool SameBytes(const NkVector<T> &a, const NkVector<T> &b) {
			return a.Size() == b.Size() &&
				   (a.Size() == 0u || memory::NkMemCompare(a.Data(), b.Data(), (nk_size)(a.Size() * sizeof(T))) == 0);
		}

		static bool SameText(const char *a, const char *b) {
			while (*a && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}

		bool NkTcSetLights(const NkScArchviz &s, const char *mapsFolder, const char **reason) {
			NkTracerScene &g = G();
			const char *r = nullptr;
			if (!g.isReady)
				r = "aucune scene preparee";
			else if ((mapsFolder == nullptr) != sPreparedFolderNull ||
					 (mapsFolder && !SameText(mapsFolder, sPreparedFolder)))
				r = "autre dossier de cartes";
			else if (!SameBytes(g.s.P, s.P) || !SameBytes(g.s.N, s.N) || !SameBytes(g.s.UV, s.UV) ||
					 !SameBytes(g.s.sorting, s.sorting) || !SameBytes(g.s.triMat, s.triMat))
				r = "autre geometrie";
			else if (!SameBytes(g.s.mats, s.mats))
				r = "autres matieres";
			if (reason)
				*reason = r;
			if (r)
				return false;
			// la lumiere seule (les champs « ambiance » de NkScArchviz, et les sources)
			g.s.sources = s.sources;
			for (int32 a = 0; a < 3; ++a) {
				g.s.soleilDir[a] = s.soleilDir[a];
				g.s.sunColor[a] = s.sunColor[a];
				g.s.cielZenith[a] = s.cielZenith[a];
				g.s.cielHorizon[a] = s.cielHorizon[a];
			}
			g.s.soleilE = s.soleilE;
			g.s.cielIntensite = s.cielIntensite;
			g.s.cielTable = s.cielTable;
			g.s.cielW = s.cielW;
			g.s.cielH = s.cielH;
			g.s.expositionEV = s.expositionEV;
			// la repartition des sources selon la puissance : LE MEME calcul que la fin de PrepareInternal (garde-le
			// egal)
			g.cdfSources.Resize(g.s.sources.Size());
			g.totalPower = 0.f;
			for (usize i = 0; i < g.s.sources.Size(); ++i) {
				g.totalPower += Max(0.f, g.s.sources[i].puissance);
				g.cdfSources[i] = g.totalPower;
			}
			LightGrid(g); // (04/12/2026) les lampes ont change : la grille aussi (sans la variable : rien)
			return true;
		}

		// Sans « static » : NkPathTracerPack.cpp (le rendu par la carte graphique) l'appelle aussi.
		bool Finaliser(const NkTcCamera &cam, const NkTcSettings &r, const char *png, const NkBuffers &tb,
					   float64 msRender, uint64 rays, const char *materiel, NkTcStats *stats);

		// (13/11) le milieu participant d'un rendu (NkTcSettings.vol*) : la boite donnee, ou celle de la scene
		void NkTcSetMedium(const NkTcSettings &r) {
			NkTracerScene &g = G();
			gMiddle = NkMiddle();
			if (r.volDensity <= 0.f)
				return;
			gMiddle.active = true;
			gMiddle.sigma = r.volDensity;
			gMiddle.albedo = Max(0.f, Min(1.f, r.volAlbedo));
			gMiddle.g = Max(-0.95f, Min(0.95f, r.volG));
			if (r.givenBoxVol) {
				gMiddle.mn = Mk(r.volBox[0], r.volBox[1], r.volBox[2]);
				gMiddle.mx = Mk(r.volBox[3], r.volBox[4], r.volBox[5]);
			} else {
				gMiddle.mn = Mk(g.s.mn[0], g.s.mn[1], g.s.mn[2]);
				gMiddle.mx = Mk(g.s.mx[0], g.s.mx[1], g.s.mx[2]);
			}
			NkPrintfOutput("[traceur] MILIEU : extinction %.4f /m, albedo %.2f, phase g %.2f, boite %.2f %.2f %.2f -> "
						   "%.2f %.2f %.2f\n",
						   (double)gMiddle.sigma, (double)gMiddle.albedo, (double)gMiddle.g, (double)gMiddle.mn.x,
						   (double)gMiddle.mn.y, (double)gMiddle.mn.z, (double)gMiddle.mx.x, (double)gMiddle.mx.y,
						   (double)gMiddle.mx.z);
		}

		bool NkTcMediumBox(float32 *mn3, float32 *mx3, float32 *sag3) {
			if (!gMiddle.active)
				return false;
			mn3[0] = gMiddle.mn.x;
			mn3[1] = gMiddle.mn.y;
			mn3[2] = gMiddle.mn.z;
			mx3[0] = gMiddle.mx.x;
			mx3[1] = gMiddle.mx.y;
			mx3[2] = gMiddle.mx.z;
			sag3[0] = gMiddle.sigma;
			sag3[1] = gMiddle.albedo;
			sag3[2] = gMiddle.g;
			return true;
		}

		// (13/11) LE BANC DU MILIEU PARTICIPANT (processeur), contre des valeurs EXACTES -- NK_REALISTE=banc_milieu.
		// Le banc d'absorption de NKCraft (vol_abs_*) mesure la transmittance ; celui-ci mesure la lumiere DIFFUSEE :
		//   1. le four blanc : ciel uniforme de radiance 1, milieu d'albedo 1 (boite de +-3 m, extinction 0,5 /m) --
		//   chaque
		//      chemin vaut 1 en moyenne : le milieu ne cree ni ne perd d'energie (vol libre, phase tiree, poursuite) ;
		//   2. la diffusion SIMPLE (rebonds = 0), soleil vertical E = 1, boite de +-3 m en x et z, +-1 m en y, regard
		//      horizontal : L = a E p(0) exp(-sigma) (1 - exp(-3 sigma)) -- la probabilite du vol libre et la
		//      transmittance vers le soleil ;
		//   3. le soleil a 45 deg, boite immense en x et z : face au soleil L = a E p(+0,7071) exp(-sigma V2), dos au
		//   soleil
		//      p(-0,7071) -- le SENS de la phase de Henyey-Greenstein ;
		//   4. la phase tiree : la moyenne de cos(theta) vaut g.
		// Contre-epreuves : NK_MILIEU_MUTATION=1 (ombres sans milieu) rougit 2 et 3 ; =phase rougit 3 et 4 ; =suite
		// rougit 1.
		int32 NkTcMediumBench() {
			int32 failures = 0;
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected) {
				NkPrintfOutput("[milieu-banc] %-52s mesure %.5f attendu %.5f (ecart %+.2f %%) : %s\n", what, mesure,
							   expected, expected != 0.0 ? (mesure / expected - 1.0) * 100.0 : 0.0,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			auto relatif = [](float64 m, float64 a) -> float64 {
				const float64 e = m / a - 1.0;
				return e < 0.0 ? -e : e;
			};
			// une scene sans surface utile (un grain tres loin : le traceur veut un triangle), un ciel uniforme, un
			// soleil
			auto prepare = [&](float32 ciel, NkTracerV3 sol, float32 E) -> bool {
				NkScArchviz s;
				const float32 pts[12] = {5000.f, 5000.f, 5000.f,   5000.01f, 5000.f, 5000.f,
										 5000.f, 5000.f, 5000.01f, 5000.01f, 5000.f, 5000.01f};
				for (int32 i = 0; i < 4; ++i) {
					for (int32 a = 0; a < 3; ++a) {
						s.P.PushBack(pts[i * 3 + a]);
						s.N.PushBack(a == 1 ? 1.f : 0.f);
					}
					s.UV.PushBack(0.f);
					s.UV.PushBack(0.f);
				}
				NkScMateriau m;
				m.color[0] = m.color[1] = m.color[2] = 0.5f;
				m.rugosite = 1.f;
				s.mats.PushBack(m);
				const uint32 q[6] = {0, 1, 2, 0, 2, 3};
				for (int32 i = 0; i < 6; ++i)
					s.sorting.PushBack(q[i]);
				s.triMat.PushBack(0);
				s.triMat.PushBack(0);
				s.soleilE = E;
				s.soleilDir[0] = sol.x;
				s.soleilDir[1] = sol.y;
				s.soleilDir[2] = sol.z;
				for (int32 a = 0; a < 3; ++a) {
					s.sunColor[a] = 1.f;
					s.cielZenith[a] = 1.f;
					s.cielHorizon[a] = 1.f;
					s.mn[a] = -50.f;
					s.mx[a] = 50.f;
				}
				s.cielIntensite = ciel;
				return NkTcPrepare(s, nullptr, nullptr);
			};
			// la radiance moyenne (sur les trois canaux) de n chemins partis de l'origine dans la direction d
			auto measure = [&](const NkTcSettings &r, NkTracerV3 d, int32 n, uint64 seed) -> float64 {
				NkTracerScene &g = G();
				NkCtx c;
				c.r = &r;
				c.soleil = Norm(Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]));
				c.soleilE = Mk(g.s.sunColor[0], g.s.sunColor[1], g.s.sunColor[2]) * g.s.soleilE;
				c.cosSoleil = g.s.sunCosHalfAngle; // (03/12/2026) le type de ciel ; avant 0.99998918f
				c.rays = 0;
				c.nonFinis = 0;
				float64 sum = 0.0;
				for (int32 i = 0; i < n; ++i) {
					NkRng rng{Blend(seed ^ ((uint64)(uint32)i * 0x9E3779B97F4A7C15ULL) ^ 0x3E1E3E1EULL)};
					NkTracerV3 a{1.f, 1.f, 1.f}, nn{0.f, 1.f, 0.f};
					float32 zz = 1e4f;
					const NkTracerV3 L = Path(g, c, Mk(0.f, 0.f, 0.f), Norm(d), rng, a, nn, zz);
					sum += ((float64)L.x + (float64)L.y + (float64)L.z) / 3.0;
				}
				return sum / (float64)n;
			};
			auto phase = [](float64 cth, float64 gg) -> float64 {
				const float64 den = 1.0 + gg * gg - 2.0 * gg * cth;
				return (1.0 - gg * gg) / (4.0 * 3.14159265358979 * den * math::NkSqrt(den));
			};
			NkTcSettings r;
			r.regulariser = false;
			r.givenBoxVol = true;
			const NkTracerV3 dirs[6] = {Mk(1.f, 0.f, 0.f),	Mk(-1.f, 0.f, 0.f),		Mk(0.f, 0.f, 1.f),
								Mk(0.f, 0.f, -1.f), Mk(0.6f, 0.48f, 0.64f), Mk(-0.3f, -0.9f, 0.3f)};
			// 1. le four blanc
			if (prepare(1.f, Mk(0.f, 1.f, 0.f), 0.f)) {
				r.rebonds = 64;
				r.volDensity = 0.5f;
				r.volAlbedo = 1.f;
				r.volG = 0.6f;
				const float32 b[6] = {-3.f, -3.f, -3.f, 3.f, 3.f, 3.f};
				for (int32 k = 0; k < 6; ++k)
					r.volBox[k] = b[k];
				NkTcSetMedium(r);
				float64 m = 0.0;
				for (int32 k = 0; k < 6; ++k)
					m += measure(r, dirs[k], 20000, 101u + (uint64)k) / 6.0;
				verdict(relatif(m, 1.0) < 0.01, "four blanc (albedo 1) : radiance moyenne", m, 1.0);
			} else
				verdict(false, "four blanc : preparation", 0.0, 1.0);
			// 2. la diffusion simple, soleil vertical, regard horizontal : 3 m de milieu devant, 1 m au-dessus
			const float64 sig = 0.3, alb = 0.8, gg = 0.6;
			if (prepare(0.f, Mk(0.f, 1.f, 0.f), 1.f)) {
				r.rebonds = 0;
				r.volDensity = (float32)sig;
				r.volAlbedo = (float32)alb;
				r.volG = (float32)gg;
				const float32 b[6] = {-3.f, -1.f, -3.f, 3.f, 1.f, 3.f};
				for (int32 k = 0; k < 6; ++k)
					r.volBox[k] = b[k];
				NkTcSetMedium(r);
				float64 m = 0.0;
				for (int32 k = 0; k < 4; ++k)
					m += measure(r, dirs[k], 40000, 201u + (uint64)k) / 4.0;
				const float64 att = alb * phase(0.0, gg) * math::NkExp(-sig) * (1.0 - math::NkExp(-3.0 * sig));
				verdict(relatif(m, att) < 0.015, "diffusion simple, soleil vertical (vol libre, ombre)", m, att);
			} else
				verdict(false, "diffusion simple : preparation", 0.0, 1.0);
			// 3. le soleil a 45 deg : face et dos
			if (prepare(0.f, Norm(Mk(1.f, 1.f, 0.f)), 1.f)) {
				r.rebonds = 0;
				const float32 b[6] = {-1000.f, -1.f, -1000.f, 1000.f, 1.f, 1000.f};
				for (int32 k = 0; k < 6; ++k)
					r.volBox[k] = b[k];
				NkTcSetMedium(r);
				const float64 tr = math::NkExp(-sig * 1.41421356237);
				const float64 mf = measure(r, Mk(1.f, 0.f, 0.f), 20000, 301u);
				const float64 mb = measure(r, Mk(-1.f, 0.f, 0.f), 20000, 302u);
				const float64 af = alb * phase(0.70710678, gg) * tr, ab = alb * phase(-0.70710678, gg) * tr;
				verdict(relatif(mf, af) < 0.01, "soleil a 45 deg, face au soleil (phase avant)", mf, af);
				verdict(relatif(mb, ab) < 0.01, "soleil a 45 deg, dos au soleil (phase arriere)", mb, ab);
			} else
				verdict(false, "soleil a 45 deg : preparation", 0.0, 1.0);
			// 4. la phase tiree : E[cos theta] = g (Henyey-Greenstein)
			{
				gMiddle.g = (float32)gg;
				NkRng rng{Blend(401u)};
				const NkTracerV3 d = Mk(0.f, 0.f, 1.f);
				float64 s = 0.0;
				const int32 n = 200000;
				for (int32 i = 0; i < n; ++i)
					s += (float64)Dot(SampleHG(d, GMiddle(), rng), d);
				s /= (float64)n;
				verdict((s - gg < 0.0 ? gg - s : s - gg) < 0.005, "phase tiree : moyenne de cos(theta) = g", s, gg);
			}
			gMiddle = NkMiddle();
			return failures;
		}

		// (05/12/2026) LE BANC DE LA REGLE DU COMPTE DE L'EMISSION (processeur) -- NK_REALISTE=banc_vitre.
		// Une vitre horizontale (deux faces paralleles a 10 m et 10,004 m, teinte 1, n = 1,5, +-1000 m), un soleil
		// vertical E = 1 de demi-angle 20 deg (le disque assez grand pour que le rebond le trouve souvent), pas de ciel
		// ; F = 0,04 a l'incidence normale, la vitre (deux faces, reflexions internes) T = (1 - F)^2 / (1 - F^2), R =
		// 2F / (1 + F). La REFERENCE ne suppose rien du BSDF (premiere version, 01:36 : a / pi suppose, le BSDF du sol
		// a aussi son reflet de Fresnel, le banc etait faux de 1,8 %) : l'estimateur du SEUL REBOND (gBenchDiskOnly :
		// le soleil compte quand un rebond tombe dans le disque, aucun rayon d'ombre), sans biais par construction.
		//   1. un sol de 1 x 1 m (albedo 0,5) SOUS la vitre, vu d'en haut : la lumiere directe (rayon d'ombre a 0,96
		//   par face)
		//      = le seul rebond, a max(3 sigma ; 0,5 %) (le modele du rayon d'ombre ignore les reflexions internes :
		//      0,16 %) ; sans la regle, le disque vu par le rebond apres la vitre s'ajoute a la lumiere directe (~ x 2)
		//      : ROUGE ;
		//   2. le regard monte droit au soleil par la vitre : L = T / Omega (le compte de la camera, avant et apres) +
		//   R x L1
		//      (le regard reflechi redescend sur le sol), a max(3 sigma ; 0,1 %) ;
		//   3. un plafond de 0,1 x 0,1 m (meme matiere, tourne vers le bas, a 10 m) au-dessus d'une vitre a -90 m : il
		//   ne voit
		//      le soleil que REFLECHI par la vitre (une vraie reflexion garde le compte) : la meme integrale que le 1
		//      au seul rebond, T remplace par R : L3 = L1(seul rebond) x R / T = L1 x 2F / (1 - F), a max(3 sigma ; 1
		//      %).
		// Contre-epreuve : NK_TRACEUR_SPEC_VITRE=0 rougit 1 (et 2, par le sol vu dans le reflet), pas 3.
		int32 NkTcGlassBench() {
			int32 failures = 0;
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected, float64 sigma) {
				NkPrintfOutput("[vitre-banc] %-46s mesure %.5f attendu %.5f (ecart %+.2f %%, sigma %.2f %%) : %s\n",
							   what, mesure, expected, (mesure / expected - 1.0) * 100.0, sigma / expected * 100.0,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			gMiddle = NkMiddle();
			gBenchDiskOnly = false;
			const float32 cosA = math::NkCos(20.f * kPi / 180.f);

			// une scene : des quadrilateres (x0 z0 x1 z1 a la hauteur y, normale +-y), chacun de sa matiere
			struct Quad {
					float32 x0, z0, x1, z1, y, ny;
					int32 mat;
			};

			auto prepare = [&](const Quad *q, int32 nq) -> bool {
				NkScArchviz s;
				NkScMateriau sol;
				sol.color[0] = sol.color[1] = sol.color[2] = 0.5f;
				sol.rugosite = 1.f;
				s.mats.PushBack(sol);
				NkScMateriau verre;
				verre.color[0] = verre.color[1] = verre.color[2] = 1.f;
				verre.rugosite = 0.f;
				verre.transmission = 1.f;
				s.mats.PushBack(verre);
				for (int32 k = 0; k < nq; ++k) {
					const uint32 b = (uint32)(s.P.Size() / 3);
					const float32 xs[4] = {q[k].x0, q[k].x1, q[k].x1, q[k].x0},
								  zs[4] = {q[k].z0, q[k].z0, q[k].z1, q[k].z1};
					for (int32 i = 0; i < 4; ++i) {
						s.P.PushBack(xs[i]);
						s.P.PushBack(q[k].y);
						s.P.PushBack(zs[i]);
						s.N.PushBack(0.f);
						s.N.PushBack(q[k].ny);
						s.N.PushBack(0.f);
						s.UV.PushBack(0.f);
						s.UV.PushBack(0.f);
					}
					const uint32 t[6] = {0, 1, 2, 0, 2, 3};
					for (int32 i = 0; i < 6; ++i)
						s.sorting.PushBack(b + t[i]);
					s.triMat.PushBack(q[k].mat);
					s.triMat.PushBack(q[k].mat);
				}
				s.soleilE = 1.f;
				s.soleilDir[0] = 0.f;
				s.soleilDir[1] = 1.f;
				s.soleilDir[2] = 0.f;
				s.sunCosHalfAngle = cosA;
				for (int32 a = 0; a < 3; ++a) {
					s.sunColor[a] = 1.f;
					s.cielZenith[a] = 0.f;
					s.cielHorizon[a] = 0.f;
					s.mn[a] = -1000.f;
					s.mx[a] = 1000.f;
				}
				s.cielIntensite = 0.f;
				return NkTcPrepare(s, nullptr, nullptr);
			};
			// la radiance moyenne (trois canaux) de n chemins partis de o dans la direction d ; sigma : l'erreur-type
			NkTcSettings r;
			r.regulariser = false;
			r.withoutSky = true;
			r.rebonds = 8;
			auto measure = [&](NkTracerV3 o, NkTracerV3 d, int32 n, uint64 seed, float64 &sigma) -> float64 {
				NkTracerScene &g = G();
				NkCtx c;
				c.r = &r;
				c.soleil = Norm(Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]));
				c.soleilE = Mk(g.s.sunColor[0], g.s.sunColor[1], g.s.sunColor[2]) * g.s.soleilE;
				c.cosSoleil = g.s.sunCosHalfAngle;
				c.rays = 0;
				c.nonFinis = 0;
				float64 sum = 0.0, sum2 = 0.0;
				for (int32 i = 0; i < n; ++i) {
					NkRng rng{Blend(seed ^ ((uint64)(uint32)i * 0x9E3779B97F4A7C15ULL) ^ 0x5EC5EC5EULL)};
					NkTracerV3 a{1.f, 1.f, 1.f}, nn{0.f, 1.f, 0.f};
					float32 zz = 1e4f;
					const NkTracerV3 L = Path(g, c, o, Norm(d), rng, a, nn, zz);
					const float64 x = ((float64)L.x + (float64)L.y + (float64)L.z) / 3.0;
					sum += x;
					sum2 += x * x;
				}
				const float64 m = sum / (float64)n;
				const float64 var = sum2 / (float64)n - m * m;
				sigma = math::NkSqrt((var > 0.0 ? var : 0.0) / (float64)n);
				return m;
			};
			auto deviation = [](float64 m, float64 a) -> float64 {
				// Écart absolu.
				return m > a ? m - a : a - m;
			};
			auto bound = [](float64 s3, float64 rel) -> float64 {
				// Le plus grand des deux seuils.
				return s3 > rel ? s3 : rel;
			};
			const float64 F = 0.04, omega = 2.0 * 3.14159265358979 * (1.0 - (float64)cosA);
			const float64 T = (1.0 - F) / (1.0 + F), RsurT = 2.0 * F / (1.0 - F);
			NkPrintfOutput("[vitre-banc] regle du compte de l'emission : %s ; soleil de 20 deg\n",
						   NkTcSpecVitre() ? "ALLUMEE" : "eteinte");
			const int32 N = 2000000;
			float64 d1 = 0.0, sd1 = 0.0;
			// 1 et 2 : la vitre a 10 m, le sol de 1 x 1 m a 0
			const Quad sc1[3] = {{-0.5f, -0.5f, 0.5f, 0.5f, 0.f, 1.f, 0},
								 {-1000.f, -1000.f, 1000.f, 1000.f, 10.f, -1.f, 1},
								 {-1000.f, -1000.f, 1000.f, 1000.f, 10.004f, 1.f, 1}};
			if (prepare(sc1, 3)) {
				float64 sg = 0.0;
				const float64 m1 = measure(Mk(0.f, 0.5f, 0.f), Mk(0.f, -1.f, 0.f), N, 501u, sg);
				gBenchDiskOnly = true;
				d1 = measure(Mk(0.f, 0.5f, 0.f), Mk(0.f, -1.f, 0.f), N, 511u, sd1);
				gBenchDiskOnly = false;
				const float64 s1 = math::NkSqrt(sg * sg + sd1 * sd1);
				NkPrintfOutput("[vitre-banc] 1. lumiere directe %.5f (sigma %.5f) ; seul rebond %.5f (sigma %.5f)\n",
							   m1, sg, d1, sd1);
				verdict(deviation(m1, d1) <= bound(3.0 * s1, 0.005 * d1),
						"1. sol sous la vitre : directe = seul rebond", m1, d1, s1);
				// (01:38) le regard reflechi par la vitre (R) redescend droit sur le sol (vu d'en haut, comme au 1) : +
				// R x d1 ; la premiere version l'oubliait (+0,44 %, cache par la borne de 0,5 %)
				const float64 m2 = measure(Mk(0.f, 5.f, 0.f), Mk(0.f, 1.f, 0.f), N, 502u, sg);
				const float64 a2 = T / omega + 2.0 * F / (1.0 + F) * d1;
				const float64 s2 = math::NkSqrt(sg * sg + (2.0 * F / (1.0 + F) * sd1) * (2.0 * F / (1.0 + F) * sd1));
				verdict(deviation(m2, a2) <= bound(3.0 * s2, 0.001 * a2), "2. regard au soleil par la vitre", m2, a2,
						s2);
			} else
				verdict(false, "1-2 : preparation", 0.0, 1.0, 0.0);
			// 3 : le plafond (tourne vers le bas) a 10 m, la vitre a -90 m
			const Quad sc3[3] = {{-0.05f, -0.05f, 0.05f, 0.05f, 10.f, -1.f, 0},
								 {-1000.f, -1000.f, 1000.f, 1000.f, -90.004f, -1.f, 1},
								 {-1000.f, -1000.f, 1000.f, 1000.f, -90.f, 1.f, 1}};
			if (prepare(sc3, 3) && d1 > 0.0) {
				float64 sg = 0.0;
				const float64 m3 = measure(Mk(0.f, 5.f, 0.f), Mk(0.f, 1.f, 0.f), N, 503u, sg);
				const float64 a3 = d1 * RsurT, s3 = math::NkSqrt(sg * sg + (sd1 * RsurT) * (sd1 * RsurT));
				verdict(deviation(m3, a3) <= bound(3.0 * s3, 0.01 * a3), "3. plafond, soleil reflechi par la vitre", m3,
						a3, s3);
			} else
				verdict(false, "3 : preparation", 0.0, 1.0, 0.0);
			return failures;
		}

		bool NkTcRender(const NkTcCamera &cam, const NkTcSettings &r, const char *png, NkTcStats *stats) {
			NkTracerScene &g = G();
			if (!g.isReady)
				return false;
			NkTcSetMedium(r);
			NkBuffers tb;
			InitTampons(tb, cam.L, cam.H);
			const NkElapsedTime t0 = NkChrono::Now();
			uint64 rays = 0;
			int32 passe = 0;
			gNonFinis = 0;
			gNodes = 0;
			gTriangles = 0;
			// (13/11) l'echantillonnage adaptatif : le plancher de luminance se pose apres le minimum d'echantillons
			// (une fraction de la luminance moyenne de l'image), puis les pixels convergés sont sautes ; on s'arrete
			// quand moins de 0,2 % des pixels restent actifs
			NkTcSettings ra = r;
			ra.adaptFloor = 0.f;
			const usize npx = (usize)cam.L * (usize)cam.H;
			// (18/12/2026) LE GRAIN PAR PAQUETS (NkZonesReglage.h) : des paquets de `adaptPacket`
			// echantillons, l'etat de chaque pixel, et le masque des pixels actifs pose entre deux paquets ; sinon le
			// chemin d'avant (paquets de 4, critere par echantillon)
			const bool byPackets = r.adaptThreshold > 0.f && r.adaptPacket > 0;
			const int32 packetSize = byPackets ? (r.adaptPacket < 64 ? r.adaptPacket : 64) : 4;
			if (byPackets) {
				tb.packets.Resize(npx);
				tb.active.Resize(npx);
				for (usize i = 0; i < npx; ++i) {
					tb.packets[i] = NkAdPixel{};
					tb.active[i] = 1u;
				}
			}
			while (tb.spp < r.spp) {
				const int32 n = (r.spp - tb.spp) < packetSize ? (r.spp - tb.spp) : packetSize;
				// (17/11) la graine de l'image dans la suite (0 : celle d'avant) -- comme le nuanceur (NkTraceurGPU)
				Passe(g, cam, ra, tb, n, passe + ra.imageSeed * 1031, rays);
				++passe;
				if (r.maxSeconds > 0.f && (NkChrono::Now() - t0).ToMilliseconds() > (float64)r.maxSeconds * 1000.0)
					break;
				if (r.adaptThreshold > 0.f && tb.spp >= r.adaptMin) {
					if (ra.adaptFloor <= 0.f) {
						float64 s = 0.0;
						for (usize i = 0; i < npx; ++i)
							s += Luminance(Mk(tb.sum[i * 3], tb.sum[i * 3 + 1], tb.sum[i * 3 + 2])) / Max(tb.nb[i], 1.f);
						ra.adaptFloor = Max(1e-6f, r.adaptRelativeFloor * (float32)(s / (float64)npx));
					}
					usize active = 0;
					if (byPackets) {
						NkAdCriterion cr;
						cr.threshold = r.adaptThreshold;
						cr.minimum = r.adaptMin;
						cr.plafond = r.spp;
						cr.floorValue = ra.adaptFloor;
						active = (usize)NkAdMask(tb.packets.Data(), cam.L, cam.H, cr, tb.active.Data());
					} else
						for (usize i = 0; i < npx; ++i)
							if (!PixelConverge(tb.sum.Data() + i * 3, tb.luminance2[i], tb.nb[i], ra))
								++active;
					if ((float64)active < 0.002 * (float64)npx)
						break;
				}
			}
			const float64 msRender = (NkChrono::Now() - t0).ToMilliseconds();
			const bool ok = Finaliser(cam, r, png, tb, msRender, rays, "processeur", stats);
			gMiddle = NkMiddle(); // (13/11) le milieu ne survit pas au rendu (les sondes, le rendu suivant)
			return ok;
		}

		// (24/11/2026, agent oidn) LE DEBRUITEUR 3 : Intel OIDN par NkDenoiserSystem (son pont, chargement dynamique),
		// sur la radiance LINEAIRE (avant l'exposition), avec l'albedo et la normale du premier impact non speculaire
		// (les auxiliaires du chemin : le ciel a l'albedo 1, le verre laisse voir ce qu'il y a derriere, comme le
		// demande Intel). Variables (bancs, contre-epreuves) : NK_OIDN_AUX = 0 (couleur seule) | albedo (sans la
		// normale) ; NK_OIDN_PREFILTRE = 1 (les auxiliaires debruites d'abord, cleanAux) ; NK_OIDN_QUALITE = rapide |
		// equilibree | haute. Absent ou refuse : l'image reste NON debruitee et le journal le DIT (jamais un autre
		// debruiteur a sa place : la contre-epreuve « debruiteur coupe » doit rester visible).
		// (24/11/2026, oidn) NK_TRACEUR_AUX_PFM=1 : les entrees LINEAIRES du debruiteur (`<png>_couleur.pfm`,
		// `_albedo.pfm`,
		// `_normale.pfm`) et sa sortie (`_debruite.pfm`) en PFM (L x H x 3 flottants, de bas en haut) : le banc d'OIDN
		// relance l'outil d'Intel (oidnDenoise) sur les memes entrees et compare (la parite du pont).
		static void WritePfm(const char *png, const char *suffixe, const NkVector<float32> &v, int32 L, int32 H) {
			if (!png || v.Size() < (usize)L * (usize)H * 3u)
				return;
			char path[640];
			int32 n = 0;
			while (png[n])
				++n;
			const int32 k = n > 4 ? n - 4 : n;
			NkSnprintf(path, sizeof(path), "%.*s_%s.pfm", (int)k, png, suffixe);
			char head[64];
			const int32 nt = NkSnprintf(head, sizeof(head), "PF\n%d %d\n-1.0\n", (int)L, (int)H);
			const usize line = (usize)L * 3u * sizeof(float32);
			NkVector<nk_uint8> o;
			o.Resize((usize)nt + line * (usize)H);
			memory::NkMemCopy(o.Data(), head, (usize)nt);
			for (int32 y = 0; y < H; ++y) // le PFM va de bas en haut ; nos images de haut en bas
				memory::NkMemCopy(o.Data() + (usize)nt + line * (usize)y, v.Data() + (usize)(H - 1 - y) * (usize)L * 3u,
								  line);
			if (!NkFile::WriteAllBytes(path, o))
				NkPrintfOutput("[traceur] PFM NON ecrit : %s\n", path);
		}

		static void DebruiterOIDN(NkVector<float32> &rgb, const NkVector<float32> &alb, const NkVector<float32> &nrm,
								  int32 L, int32 H, bool logOnce) {
			const char *aux = env::GetEnvVar("NK_OIDN_AUX");
			const bool withoutAux = aux && aux[0] == '0';
			const bool albedoOnly = aux && aux[0] == 'a';
			const char *pf = env::GetEnvVar("NK_OIDN_PREFILTRE");
			const char *qu = env::GetEnvVar("NK_OIDN_QUALITE");
			NkVector<float32> output;
			output.Resize(rgb.Size());
			NkDenoiseImage img;
			img.color = rgb.Data();
			img.albedo = withoutAux ? nullptr : alb.Data();
			img.normal = (withoutAux || albedoOnly) ? nullptr : nrm.Data();
			img.output = output.Data();
			img.width = L;
			img.height = H;
			img.hdr = true;
			img.prefiltrerAux = pf && pf[0] == '1';
			img.quality = !qu ? 0 : qu[0] == 'r' ? 4 : qu[0] == 'e' ? 5 : qu[0] == 'h' ? 6 : 0;
			NkDenoiseSummary b;
			if (NkDenoiserSystem::DebruiterImage(img, &b)) {
				const usize n = rgb.Size();
				for (usize i = 0; i < n; ++i)
					rgb[i] = output[i];
				if (logOnce)
					NkPrintfOutput(
						"[traceur] DEBRUITEUR OIDN %d.%d.%d (%s) : %s%s, %.0f ms (preparation %.0f ms)%s%s\n",
						(int)(b.version / 10000), (int)(b.version / 100 % 100), (int)(b.version % 100), b.device,
						withoutAux	 ? "couleur seule"
						: albedoOnly ? "couleur + albedo"
									 : "couleur + albedo + normale",
						img.prefiltrerAux && !withoutAux ? " (auxiliaires prefiltres)" : "",
						b.msFilter + b.msPreparation, b.msPreparation, b.reason[0] ? " ; " : "", b.reason);
				return;
			}
			static bool alreadySaid = false;
			if (logOnce || !alreadySaid)
				NkPrintfOutput("[traceur] DEBRUITEUR OIDN ABSENT : %s -- image NON debruitee\n", b.reason);
			alreadySaid = true;
		}

		// LA FIN COMMUNE au processeur et a la carte graphique : moyennes, exposition, image brute,
		// debruiteur, image finale, compte rendu.
		bool Finaliser(const NkTcCamera &cam, const NkTcSettings &r, const char *png, const NkBuffers &tbImage,
							  float64 msRender, uint64 rays, const char *materiel, NkTcStats *stats) {
			NkTracerScene &g = G();
			// (24/11/2026, film-final-maison) LE TEMPS DE CHAQUE ETAPE de la fin d'image (le film trace : ~6 s par
			// image hors rendu et hors OIDN) : une ligne « [traceur] FIN D'IMAGE » par image ecrite
			const NkElapsedTime tF0 = NkChrono::Now();
			// (17/11/2026) LE DEBRUITAGE TEMPOREL (NkTcSettings.temporel) : les sommes de l'image recoivent
			// l'historique reprojete AVANT tout le reste (moyennes, balance, exposition, debruiteur) ; sans lui,
			// l'image seule
			NkBuffers tbTemporel;
			const NkBuffers &tb = Temporel(cam, r, tbImage, tbTemporel) ? tbTemporel : tbImage;
			const NkElapsedTime tF1 = NkChrono::Now();
			NkVector<float32> rgb, alb, nrm, z, var, dir, varI;
			Moyennes(tb, cam.L, cam.H, rgb, alb, nrm, z, var, dir, varI);
			const NkElapsedTime tF2 = NkChrono::Now();
			// (10/11/2026) LA BALANCE DES BLANCS, sur la radiance (avant l'exposition et le debruiteur) :
			// une temperature a neutraliser (K, la teinte de NkLightEffectiveColor), ou la moyenne d'une
			// fenetre posee sur une surface blanche. Gains a luminance constante : seule la teinte bouge.
			if (r.balanceK > 0.f || r.balanceX >= 0 || r.worldBalance) {
				NkTracerV3 tint{1.f, 1.f, 1.f};
				const char *what = "temperature";
				if (r.worldBalance && !(r.balanceX >= 0 && r.balanceY >= 0)) {
					// (12/11) la teinte MOYENNE : en argile, celle des seules surfaces d'argile (albedo 0,8 : le
					// ciel et les vitres, d'albedo 1, n'y entrent pas)
					what = r.argile ? "argile moyenne" : "image moyenne";
					NkTracerV3 s{0.f, 0.f, 0.f};
					int32 nb = 0;
					const usize n = (usize)cam.L * (usize)cam.H;
					for (usize i = 0; i < n; ++i) {
						if (r.argile && Abs(alb[i * 3 + 1] - kArgileAlbedo) > 0.02f)
							continue;
						s = s + Mk(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2]);
						++nb;
					}
					if (nb > 0)
						tint = s * (1.f / (float32)nb);
				} else if (r.balanceX >= 0 && r.balanceY >= 0) {
					what = "surface blanche";
					NkTracerV3 s{0.f, 0.f, 0.f};
					int32 nb = 0;
					for (int32 y = r.balanceY - r.balanceR; y <= r.balanceY + r.balanceR; ++y)
						for (int32 x = r.balanceX - r.balanceR; x <= r.balanceX + r.balanceR; ++x) {
							if (x < 0 || y < 0 || x >= cam.L || y >= cam.H)
								continue;
							const usize i = ((usize)y * (usize)cam.L + (usize)x) * 3u;
							s = s + Mk(rgb[i], rgb[i + 1], rgb[i + 2]);
							++nb;
						}
					if (nb > 0)
						tint = s * (1.f / (float32)nb);
				} else {
					NkLightDesc ld;
					ld.color = {1.f, 1.f, 1.f};
					ld.temperatureK = r.balanceK;
					const NkVec3f t = NkLightEffectiveColor(ld);
					ld.temperatureK = 6500.f;
					const NkVec3f b = NkLightEffectiveColor(ld);
					tint = Mk(t.x / Max(b.x, 1e-4f), t.y / Max(b.y, 1e-4f), t.z / Max(b.z, 1e-4f));
				}
				const float32 lt = Luminance(tint);
				const NkTracerV3 gain = Mk(lt / Max(tint.x, 1e-6f), lt / Max(tint.y, 1e-6f), lt / Max(tint.z, 1e-6f));
				const usize n = (usize)cam.L * (usize)cam.H;
				for (usize i = 0; i < n; ++i) {
					rgb[i * 3] *= gain.x;
					rgb[i * 3 + 1] *= gain.y;
					rgb[i * 3 + 2] *= gain.z;
					dir[i * 3] *= gain.x; // (13/11) le direct suit la meme balance
					dir[i * 3 + 1] *= gain.y;
					dir[i * 3 + 2] *= gain.z;
				}
				if (png) // (17/11) la vue progressive (en memoire) ne l'ecrit pas a chaque image
					NkPrintfOutput("[traceur] BALANCE DES BLANCS (%s) : gains %.3f %.3f %.3f\n", what, (double)gain.x,
								   (double)gain.y, (double)gain.z);
			}
			// (12/11) les niveaux de gris : la luminance, avant l'exposition (le debruiteur garde ses aretes)
			if (r.grey) {
				const usize n = (usize)cam.L * (usize)cam.H;
				for (usize i = 0; i < n; ++i) {
					const float32 l = Luminance(Mk(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2]));
					rgb[i * 3] = rgb[i * 3 + 1] = rgb[i * 3 + 2] = l;
					const float32 ld = Luminance(Mk(dir[i * 3], dir[i * 3 + 1], dir[i * 3 + 2])); // (13/11) le direct suit
					dir[i * 3] = dir[i * 3 + 1] = dir[i * 3 + 2] = ld;
				}
			}
			// l'exposition : celle de la scene (EV), ou une EV manuelle, ou automatique a la cle `cleExpo`
			const float32 ev = r.evManuel > -100.f ? r.evManuel : g.s.expositionEV;
			float32 expo = 1000.f / (1.2f * (float32)math::NkPow(2.0, (float64)ev));
			if (r.expoAuto) {
				float64 sl = 0.0;
				const usize n = (usize)cam.L * (usize)cam.H;
				for (usize i = 0; i < n; ++i)
					sl += math::NkLog((float64)Luminance(Mk(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2])) + 1e-4);
				expo = r.expoKey / (float32)math::NkExp(sl / (float64)n);
			}
			// (10/11) l'argile avait une exposition « haute cle » (+1 IL) en dur ; (12/11) c'est desormais la cle des
			// reglages de l'argile (NKCraft : 0,13 par defaut), posee par l'appelant dans `cleExpo`
			// (17/11/2026) sans chemin (la vue progressive, en memoire) : ni image brute ni ligne de journal
			bool ok = true;
			// (24/11/2026, film-final-maison) NK_TRACEUR_BRUT=0 : pas d'image brute (8 Mo de PNG par image du film, lue
			// par personne pendant le rendu) ; sans la variable, comme avant
			static const char *sRaw = env::GetEnvVar("NK_TRACEUR_BRUT");
			const bool writeRaw = !(sRaw && sRaw[0] == '0');
			const NkElapsedTime tF3 = NkChrono::Now();
			if (png && writeRaw) {
				char raw[600];
				int32 n = 0;
				while (png[n])
					++n;
				int32 k = n > 4 ? n - 4 : n;
				NkSnprintf(raw, sizeof(raw), "%.*s_brut.png", (int)k, png);
				ok = WritePng(raw, rgb, cam.L, cam.H, expo);
			}
			const char *auxPfm =
				png ? env::GetEnvVar("NK_TRACEUR_AUX_PFM") : nullptr; // (24/11/2026, oidn) le banc de parite
			const bool pfm = auxPfm && auxPfm[0] == '1';
			if (pfm) {
				WritePfm(png, "couleur", rgb, cam.L, cam.H);
				WritePfm(png, "albedo", alb, cam.L, cam.H);
				WritePfm(png, "normale", nrm, cam.L, cam.H);
			}
			const NkElapsedTime t1 = NkChrono::Now();
			// (13/11) le debruiteur 2 (direct et indirect a part, variance prefiltree) ; 1 : l'ancien (contre-epreuve)
			if (r.debruiter && r.debruiteur == 1)
				Debruiter(rgb, alb, nrm, z, var, cam.L, cam.H, r.regulariser);
			else if (r.debruiter && r.debruiteur == 3) // (24/11/2026, oidn) Intel OIDN, par NkDenoiserSystem
				DebruiterOIDN(rgb, alb, nrm, cam.L, cam.H, png != nullptr);
			else if (r.debruiter)
				Debruiter2(rgb, dir, alb, nrm, z, var, varI, cam.L, cam.H);
			const float64 msDeb = (NkChrono::Now() - t1).ToMilliseconds();
			if (pfm)
				WritePfm(png, "debruite", rgb, cam.L, cam.H);
			// (14/12/2026, rendu-film-propre) LE LISSAGE TEMPOREL APRES LE DEBRUITEUR (SmoothAfter ; eteint par defaut
			// : sans NK_TRACEUR_TEMPOREL_APRES, l'image d'avant au bit pres) ; les images ecrites seulement (pas la vue
			// progressive en memoire)
			if (png) {
				static const float32 sWeightsAfter = SimpleReal(env::GetEnvVar("NK_TRACEUR_TEMPOREL_APRES"), 0.f);
				SmoothAfter(cam, sWeightsAfter, rgb, z, nrm, &alb, true);
			}
			// (13/11) LA FINITION (NkFinitionImage) : sur l'image exposee, avant l'ACES ; l'image brute n'est pas
			// touchee ; tout a zero (le defaut) : le chemin d'avant, au pixel
			const NkElapsedTime tF4 = NkChrono::Now();
			NkElapsedTime tF5 = tF4;
			const bool inBackground =
				png && BackgroundEndRequested(); // (24/11/2026, film-final-maison) la fin d'image en tache de fond
			if (inBackground)
				ok = LaunchBackgroundEnd(png, rgb, cam.L, cam.H, expo, r.end, 18.f / Max(1.f, cam.focaleMM)) && ok;
			else if (r.end.Active()) {
				const usize nn = (usize)cam.L * (usize)cam.H * 3u;
				for (usize i = 0; i < nn; ++i)
					rgb[i] *= expo;
				NkFinishingApply(r.end, rgb.Data(), cam.L, cam.H, 18.f / Max(1.f, cam.focaleMM));
				tF5 = NkChrono::Now();
				ok = WritePng(png, rgb, cam.L, cam.H, 1.f, true) && ok;
			} else
				ok = WritePng(png, rgb, cam.L, cam.H, expo, true) && ok;
			if (png) {
				const NkElapsedTime tF6 = NkChrono::Now();
				NkPrintfOutput("[traceur] FIN D'IMAGE : temporel %.0f ms, moyennes %.0f ms, balance et exposition %.0f "
							   "ms, image brute %.0f ms%s, "
							   "debruiteur %.0f ms, finition %.0f ms, image %.0f ms%s ; total %.0f ms\n",
							   (tF1 - tF0).ToMilliseconds(), (tF2 - tF1).ToMilliseconds(), (tF3 - tF2).ToMilliseconds(),
							   (t1 - tF3).ToMilliseconds(), writeRaw ? "" : " (NK_TRACEUR_BRUT=0)", msDeb,
							   (tF5 - tF4).ToMilliseconds(), (tF6 - tF5).ToMilliseconds(),
							   inBackground ? " (finition et image EN FOND : la copie seule)" : "",
							   (tF6 - tF0).ToMilliseconds());
			}
			if (stats) {
				stats->msRender = msRender;
				stats->msDebruitage = msDeb;
				stats->sppDone = tb.spp;
				// (18/12/2026) les echantillons MOYENS par pixel et les pixels arrives au plafond
				{
					const usize npx = (usize)cam.L * (usize)cam.H;
					float64 s = 0.0;
					int32 auPlafond = 0;
					if (npx > 0 && tb.nb.Size() == npx) {
						for (usize i = 0; i < npx; ++i) {
							s += (float64)tb.nb[i];
							auPlafond += tb.nb[i] >= (float32)tb.spp ? 1 : 0;
						}
						stats->meanSpp = (float32)(s / (float64)npx);
					} else {
						stats->meanSpp = (float32)tb.spp;
						auPlafond = (int32)npx;
					}
					stats->pixelsPlafond = auPlafond;
				}
				stats->rays = rays;
				stats->fils = (int32)threading::NkThreadPool::GetGlobal().GetNumWorkers();
			}
			if (!png)
				return ok;
			NkPrintfOutput("[traceur] RENDU (%s) %s : %dx%d, %d ech./pixel, %.1f s de rendu + %.1f s de debruitage, "
						   "%.1f Mrayons/s, %d fils, "
						   // (03/12/2026) le compte EXACT des rayons en fin de ligne (le banc du compteur le relit)
						   "exposition x%.3f (%s), %llu echantillon(s) non fini(s) ecarte(s) ; par rayon : %.1f "
						   "noeuds, %.1f triangles ; %llu rayons\n",
						   materiel, png, (int)cam.L, (int)cam.H, (int)tb.spp, msRender / 1000.0, msDeb / 1000.0,
						   msRender > 0.0 ? (float64)rays / msRender / 1000.0 : 0.0,
						   (int)threading::NkThreadPool::GetGlobal().GetNumWorkers(), (double)expo,
						   r.expoAuto ? "auto" : "EV de la scene", (unsigned long long)gNonFinis,
						   rays ? (float64)gNodes / (float64)rays : 0.0,
						   rays ? (float64)gTriangles / (float64)rays : 0.0, (unsigned long long)rays);
			// (18/12/2026) LA MESURE de la phase 2 : avec l'echantillonnage adaptatif, les echantillons
			// MOYENS par pixel (le nombre de la ligne d'au-dessus est celui du pixel le plus servi) et les pixels
			// arrives au plafond ; une ligne a part (la ligne RENDU finit par les rayons, que le banc du compteur
			// relit). Sans l'adaptatif : rien, la sortie d'avant.
			if (r.adaptThreshold > 0.f) {
				const usize npx = (usize)cam.L * (usize)cam.H;
				float64 sNb = 0.0;
				int32 auPlafond = 0;
				if (npx > 0 && tb.nb.Size() == npx)
					for (usize i = 0; i < npx; ++i) {
						sNb += (float64)tb.nb[i];
						auPlafond += tb.nb[i] >= (float32)r.spp ? 1 : 0;
					}
				NkPrintfOutput("[traceur] ADAPTATIF (%s) : %.2f ech./pixel en moyenne, plafond %d, %d pixel(s) au "
							   "plafond sur %d ; "
							   "seuil %.4f, minimum %d, paquet %d\n",
							   materiel, npx > 0 ? sNb / (float64)npx : 0.0, (int)r.spp, (int)auPlafond, (int)npx,
							   (double)r.adaptThreshold, (int)r.adaptMin, (int)r.adaptPacket);
			}
			NkFflush(NkStdStream::NK_StdStream_Output);
			return ok;
		}

		// =====================================================================
		//  (10/11) LES RAYONS D'UNE SONDE (NkSondesIrradiance.cpp)
		// =====================================================================
		bool NkTcProbeRays(const float32 o[3], const float32 *dirs, int32 n, uint64 seed, float32 dmax,
						   const NkTcSettings &r, float32 *rad3, float32 *dist, uint8 *dos, uint64 *rays) {
			NkTracerScene &g = G();
			if (!g.isReady || !dirs || n <= 0)
				return false;
			NkCtx c;
			c.r = &r;
			c.soleil = Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]);
			c.soleilE = Mk(g.s.sunColor[0], g.s.sunColor[1], g.s.sunColor[2]) * g.s.soleilE;
			c.cosSoleil = g.s.sunCosHalfAngle; // (03/12/2026) le type de ciel ; avant 0.99998918f
			c.rays = 0;
			c.nonFinis = 0;
			c.probe = true;
			const NkTracerV3 po = Mk(o[0], o[1], o[2]);
			for (int32 i = 0; i < n; ++i) {
				const NkTracerV3 d = Norm(Mk(dirs[i * 3], dirs[i * 3 + 1], dirs[i * 3 + 2]));
				NkRng rng{Blend(seed ^ ((uint64)(uint32)i * 0x9E3779B97F4A7C15ULL) ^ 0x5D0E5D0EULL)};
				// le premier impact (le verre compris : pour la VISIBILITE, une vitre est un mur) et sa
				// face : « dos » = le rayon frappe l'arriere de la surface (la normale du maillage)
				NkImpact h;
				++c.rays;
				float32 t = dmax;
				uint8 arriere = 2; // 2 : le rayon s'echappe vers le ciel (aucun impact)
				if (Tracer(g, po, d, 1e6f, h)) {
					arriere = 0;
					t = Min(h.t, dmax);
					const NkTriangle &tr = g.tris.Data()[h.sorting];
					const NkScMateriau &m = g.s.mats.Data()[tr.mat];
					if (m.transmission <= 0.5f) {
						const float32 w0 = 1.f - h.b1 - h.b2;
						const float32 *N = g.s.N.Data();
						const NkTracerV3 ns = Mk(N[tr.i0 * 3] * w0 + N[tr.i1 * 3] * h.b1 + N[tr.i2 * 3] * h.b2,
										 N[tr.i0 * 3 + 1] * w0 + N[tr.i1 * 3 + 1] * h.b1 + N[tr.i2 * 3 + 1] * h.b2,
										 N[tr.i0 * 3 + 2] * w0 + N[tr.i1 * 3 + 2] * h.b1 + N[tr.i2 * 3 + 2] * h.b2);
						arriere = Dot(ns, d) > 0.f ? 1u : 0u;
					}
				}
				NkTracerV3 a{1.f, 1.f, 1.f}, nn{0.f, 1.f, 0.f};
				float32 zz = 1e4f;
				NkTracerV3 Lc = Path(g, c, po, d, rng, a, nn, zz);
				if (!(Lc.x == Lc.x && Lc.y == Lc.y && Lc.z == Lc.z) || Lc.x > 1e20f || Lc.y > 1e20f || Lc.z > 1e20f)
					Lc = NkTracerV3{0.f, 0.f, 0.f};
				rad3[i * 3] = Lc.x;
				rad3[i * 3 + 1] = Lc.y;
				rad3[i * 3 + 2] = Lc.z;
				dist[i] = t;
				dos[i] = arriere;
			}
			if (rays)
				*rays += c.rays;
			return true;
		}

		// (20/11/2026) le rayon d'ombre du soleil, pour la mesure de la piece sombre (le soleil a travers une
		// vitre)
		bool NkTcRayTransmission(const float32 o[3], const float32 d[3], float32 tmax, float32 tr3[3]) {
			NkTracerScene &g = G();
			if (!g.isReady || !o || !d || !tr3)
				return false;
			const NkTracerV3 t = Transmission(g, Mk(o[0], o[1], o[2]), Norm(Mk(d[0], d[1], d[2])), tmax);
			tr3[0] = t.x;
			tr3[1] = t.y;
			tr3[2] = t.z;
			return true;
		}

		// (09/12/2026) les lampes de la scene preparee (les sondes de reflet, NkSondesReflet.cpp) ; nul sans scene
		const NkScSource *NkTcSources(usize &n) {
			NkTracerScene &g = G();
			n = g.isReady ? g.s.sources.Size() : 0u;
			return n > 0u ? g.s.sources.Data() : nullptr;
		}

		// (09/12/2026) L'ECLAIREMENT DIRECT D'UN POINT par TOUTES les sources de la scene (la carte de lumiere,
		// NkLightMap.cpp) : l'intensite, le cone et la distance de Directe, sans tirage. Les rayons d'ombre vont vers
		// des points FIXES de la sphere de la source (un tetraedre) : aucun grain dans la carte.
		bool NkTcEclairementDirect(const float32 p[3], const float32 n[3], float32 threshold, float32 rgb[3],
								   uint64 *rays, bool corner) {
			NkTracerScene &g = G();
			if (!g.isReady || !p || !n || !rgb)
				return false;
			rgb[0] = rgb[1] = rgb[2] = 0.f;
			const NkTracerV3 o = Mk(p[0], p[1], p[2]), no = Mk(n[0], n[1], n[2]);
			const usize ns = g.s.sources.Size();
			const NkScSource *SRC = g.s.sources.Data();
			auto part = [&](const NkScSource &q) { // l'eclairement sans ombre, sans couleur (Directe, « ph »)
				const NkTracerV3 dv = Mk(q.p[0], q.p[1], q.p[2]) - o;
				const float32 c = Dot(no, dv);
				if (c <= 0.f)
					return 0.f;
				const float32 d2 = Max(Dot(dv, dv), q.radius * q.radius + 1e-4f);
				const float32 inv = 1.f / Root(d2);
				float32 ph = q.intensite * c * inv / d2;
				if (q.type == 1) {
					const float32 ca = -Dot(dv, Mk(q.dir[0], q.dir[1], q.dir[2])) * inv;
					ph *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
				}
				return ph;
			};
			float32 total = 0.f;
			for (usize i = 0; i < ns; ++i)
				total += part(SRC[i]);
			if (!(total > 0.f))
				return true;
			static const float32 kCorners[4][3] = {{0.57735f, 0.57735f, 0.57735f},
												   {-0.57735f, -0.57735f, 0.57735f},
												   {-0.57735f, 0.57735f, -0.57735f},
												   {0.57735f, -0.57735f, -0.57735f}};
			NkTracerV3 E{0.f, 0.f, 0.f}, remaining{0.f, 0.f, 0.f}, tr{0.f, 0.f, 0.f};
			if (threshold < 0.f) { // LA REFERENCE : chaque source, ses points au hasard sur la sphere (comme Directe)
				const int32 tirages = (int32)Max(1.f, -threshold);
				uint32 h = 2166136261u;
				for (int32 k = 0; k < 3; ++k)
					h = (h ^ (uint32)(int32)(p[k] * 8192.f)) * 16777619u;
				auto alea = [&h]() {
					h ^= h << 13;
					h ^= h >> 17;
					h ^= h << 5;
					return (float32)(h >> 8) * (1.f / 16777216.f);
				};
				h |= 1u;
				for (usize i = 0; i < ns; ++i) {
					const NkScSource &q = SRC[i];
					const float32 ph = part(q);
					if (ph <= 0.f)
						continue;
					NkTracerV3 t{0.f, 0.f, 0.f};
					for (int32 k = 0; k < tirages; ++k) {
						const float32 z = 1.f - 2.f * alea(), a = 2.f * kPi * alea(), rz = Root(Max(0.f, 1.f - z * z));
						const NkTracerV3 dv =
							Mk(q.p[0], q.p[1], q.p[2]) + Mk(rz * math::NkCos(a), z, rz * math::NkSin(a)) * q.radius - o;
						const float32 dl = Root(Max(Dot(dv, dv), 1e-8f));
						t = t + Transmission(g, o, dv * (1.f / dl), dl - 2e-3f) * (1.f / (float32)tirages);
					}
					if (rays)
						*rays += (uint64)tirages;
					E = E + Mul(Mk(q.color[0], q.color[1], q.color[2]) * ph, t);
				}
				rgb[0] = E.x;
				rgb[1] = E.y;
				rgb[2] = E.z;
				return true;
			}
			float32 vu = 0.f, pese = 0.f;
			const NkScSource *prec =
				nullptr; // plusieurs cones au meme point (un spot decrit par anneaux) : une seule ombre
			int32 precPoints = 0;
			uint64 ry = 0;
			for (usize i = 0; i < ns; ++i) {
				const NkScSource &q = SRC[i];
				const float32 ph = part(q);
				if (ph <= 0.f)
					continue;
				const NkTracerV3 c = Mk(q.color[0], q.color[1], q.color[2]) * ph;
				if (ph < threshold * total) { // trop faible pour un rayon a elle : la visibilite moyenne des autres
					remaining = remaining + c;
					continue;
				}
				const int32 points = ph > 0.01f * total ? 4 : 1;
				const bool same = prec && precPoints >= points && prec->p[0] == q.p[0] && prec->p[1] == q.p[1] &&
								  prec->p[2] == q.p[2] && prec->radius == q.radius;
				if (!same) {
					tr = NkTracerV3{0.f, 0.f, 0.f};
					for (int32 k = 0; k < points; ++k) {
						NkTracerV3 target = Mk(q.p[0], q.p[1], q.p[2]);
						// un seul point : le CENTRE. Un coin fixe de la sphere, essaye et mesure (NkClDirectBench), perd
						// 7 % sur les sols (0,927 de la reference contre 0,984) : il ne sert plus que de contre-epreuve
						const int32 c4 = points > 1 ? k : (int32)((i * 2654435761ull >> 7) & 3ull);
						if (points > 1 || corner)
							target = target + Mk(kCorners[c4][0], kCorners[c4][1], kCorners[c4][2]) * q.radius;
						const NkTracerV3 dv = target - o;
						const float32 dl = Root(Max(Dot(dv, dv), 1e-8f));
						++ry;
						tr = tr + Transmission(g, o, dv * (1.f / dl), dl - 2e-3f) * (1.f / (float32)points);
					}
					prec = &q;
					precPoints = points;
				}
				E = E + Mul(c, tr);
				vu += ph * Luminance(tr);
				pese += ph;
			}
			E = E + remaining * (pese > 0.f ? vu / pese : 1.f);
			rgb[0] = E.x;
			rgb[1] = E.y;
			rgb[2] = E.z;
			if (rays)
				*rays += ry;
			return true;
		}

		// =====================================================================
		//  POUR LA CARTE GRAPHIQUE : la scene preparee, a plat (NkTracerGPU.cpp)
		// =====================================================================
		// (13/11/2026) UN ENTIER AU BIT PRES dans un vec4 de flottants : son motif binaire, relu par floatBitsToInt
		// dans le nuanceur. Un flottant n'est exact que jusqu'a 2^24 : la maison de l'agent archviz (6,8 M triangles,
		// 20 M sommets, scene de 1,17 Go = 77 M vec4, cartes de 266 Mo) depassait -- indices de sommets et decalages
		// arrondis, cartes melangees au-dela de 162 matieres (l'endroit ou la table tombait sur un decalage non
		// representable). (05/12/2026) LA REGLE DU COMPTE DE L'EMISSION (NkPathTracerCore.h) : lue une fois par
		// processus. Le defaut (kDefaultGlassSpec) : la regle d'abord en option, pour la preuve (critere du
		// coordinateur, 05/12) ; prouvee (banc du processeur NkTcGlassBench ; carte : P8a, criteres_regle_spec.txt S2),
		// elle devient le DEFAUT a 01 h 59 : c'est un bug de justesse (le soleil vu par une vitre compte deux fois).
		// NK_TRACEUR_SPEC_VITRE=0 rend l'ancien. (v d'avant, gardee : constexpr bool kDefaultGlassSpec = false;)
		bool NkTcSpecVitre() {
			constexpr bool kDefaultGlassSpec = true;
			static const bool r = [] {
				const char *v = env::GetEnvVar("NK_TRACEUR_SPEC_VITRE");
				if (v && v[0] == '1')
					return true;
				if (v && v[0] == '0')
					return false;
				return kDefaultGlassSpec;
			}();
			return r;
		}

		// (05/12/2026) LA VITRE MINCE (NkPathTracerCore.h) : lue une fois par processus ; eteinte par defaut
		bool NkTcVitreMince() {
			static const bool r = [] {
				const char *v = env::GetEnvVar("NK_TRACEUR_VITRE_MINCE");
				return v && v[0] == '1';
			}();
			return r;
		}

		float32 NkTcBits(int32 v) {
			// NK_TRACEUR_BITS_MUTATION=1 : la contre-epreuve du banc -- l'entier passe d'abord par un flottant, comme
			// avant (arrondi au-dela de 2^24)
			static const bool mutation = env::GetEnvVar("NK_TRACEUR_BITS_MUTATION") != nullptr;

			union {
					int32 i;
					float32 f;
			} u;

			u.i = mutation ? (int32)(float32)v : v;
			return u.f;
		}

		bool NkTcTrianglesOrdonnes(NkVector<float32> &pos) {
			NkTracerScene &g = G();
			if (!g.isReady)
				return false;
			static const bool mutation = env::GetEnvVar("NK_RTX_ORDRE_MUTATION") != nullptr;
			const usize n = g.order.Size();
			pos.Resize(n * 9u);
			for (usize i = 0; i < n; ++i) {
				const NkTriangle &t = g.tris[mutation ? i : g.order[i]];
				const NkTracerV3 v1 = t.v0 + t.e1, v2 = t.v0 + t.e2;
				const float32 p9[9] = {t.v0.x, t.v0.y, t.v0.z, v1.x, v1.y, v1.z, v2.x, v2.y, v2.z};
				for (int32 k = 0; k < 9; ++k)
					pos[i * 9u + (usize)k] = p9[k];
			}
			return n > 0;
		}

	} // namespace renderer
} // namespace nkentseu
