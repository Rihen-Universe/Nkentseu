/**
 * @file NkPathTracerOutput.cpp
 * @brief Traceur de chemins : écriture de l'image et débruitage.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"
#include "NKRenderer/Tools/PathTracer/NkEnergyTables.h" // (28/12/2026) l'albedo directionnel des lobes
#include "NKRenderer/Tools/PathTracer/NkTuningZones.h" // (18/12/2026) le grain par paquets
#include "NKRenderer/Tools/PathTracer/NkProceduralMaterials.h"
#include "NKRenderer/Materials/NkCarPaint.h"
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
#include "NKRenderer/Tools/PostProcess/NkColorGrading.h" // (02/12/2026) l'etalonnage de l'image finale (WritePng)
#include "NkPathTracerInternal.h"

namespace nkentseu {
	namespace renderer {

		using namespace pt_interne;

		namespace pt_interne {

			// (17/11/2026) LA SORTIE EN MEMOIRE (NkTcFinaliserSommesRGBA) : un chemin nul ecrit ici (L x H x 4, haut en
			// bas)
			uint8 *gRgbaOutput = nullptr;

			// (02/12/2026) `etalonner` : L'ETALONNAGE DES COULEURS du traceur final (NkColorGrading.h,
			// NkTracerGradingSet) : la table posee par l'application, lue apres l'ACES, avant l'encodage sRGB, sur
			// l'image finale seulement (jamais l'image brute). Aucune table posee (le defaut) : les memes calculs, au
			// bit.
			bool WritePng(const char *path, const NkVector<float32> &rgb, int32 L, int32 H, float32 expo,
						  bool etalonner) {
				NkVector<float32> tEt;
				uint32 nEt = 0u;
				const bool et = etalonner && NkTracerGradingCopy(tEt, nEt); // une copie par image (sous le verrou)
				// (02/12/2026) LE GRAIN du traceur final (NkTracerGradingGrain, la loi de pp_tonemap :
				// NkGrainFilm), apres la table, avant l'encodage sRGB ; 0 (le defaut) : les memes calculs, au bit.
				const float32 grain = etalonner ? NkTracerGradingGrainStrength() : 0.f;
				auto pixel = [&](usize i, uint8 *o) {
					float32 c[3] = {Aces(rgb[i] * expo), Aces(rgb[i + 1] * expo), Aces(rgb[i + 2] * expo)};
					if (et)
						NkGradingReadTable(tEt.Data(), nEt, c, true);
					if (grain > 0.f && L > 0) {
						const usize p = i / 3u;
						NkGrainFilm((float32)(p % (usize)L), (float32)(p / (usize)L), grain, c);
					}
					o[0] = Srgb8Written(c[0]);
					o[1] = Srgb8Written(c[1]);
					o[2] = Srgb8Written(c[2]);
					o[3] = 255;
				};
				if (!path) {
					if (!gRgbaOutput)
						return false;
					const usize n = (usize)L * (usize)H;
					for (usize p = 0; p < n; ++p)
						pixel(p * 3, gRgbaOutput + p * 4);
					return true;
				}
				NkImage im = NkImage::Create((uint32)L, (uint32)H, 4, 0u);
				if (!im.IsValid())
					return false;
				for (int32 y = 0; y < H; ++y) {
					uint8 *ln = im.RowPtr(y);
					for (int32 x = 0; x < L; ++x)
						pixel(((usize)y * (usize)L + (usize)x) * 3, ln + x * 4);
				}
				// (24/11/2026, film-final-maison) NK_TRACEUR_FORMAT=qoi : l'image en QOI, sans perte et en une passe
				// (un PNG de 1,6 Mpx prend ~2 s a NkImage::SavePNG) ; le meme nom, en .qoi. Sans la variable : PNG,
				// comme avant.
				static const char *sFmt = env::GetEnvVar("NK_TRACEUR_FORMAT");
				if (sFmt && sFmt[0] == 'q') {
					char q[600];
					int32 n = 0;
					while (path[n] && n < 595) {
						q[n] = path[n];
						++n;
					}
					q[n] = 0;
					if (n > 4 && q[n - 4] == '.') {
						q[n - 3] = 'q';
						q[n - 2] = 'o';
						q[n - 1] = 'i';
					}
					return im.SaveQOI(q);
				}
				return im.SavePNG(path);
			}

			NkBackgroundEnd &FF() {
				static NkBackgroundEnd f;
				return f;
			}

			bool BackgroundEndRequested() {
				static const char *s = env::GetEnvVar("NK_TRACEUR_ECRITURE_FOND");
				return s && s[0] == '1';
			}

			void FinishBackgroundEnd() {
				NkBackgroundEnd &f = FF();
				if (!f.active)
					return;
				f.thread.Join();
				f.active = false;
				if (!f.ok)
					NkPrintfOutput("[traceur] FIN D'IMAGE EN FOND : ECRITURE REFUSEE pour %s\n", f.path);
			}

			// rgb : l'image debruitee, AVANT l'exposition ; la tache l'expose, la finit et l'ecrit
			bool LaunchBackgroundEnd(const char *png, const NkVector<float32> &rgb, int32 L, int32 H, float32 expo,
									 const NkFinish &end, float32 tanHalfV) {
				FinishBackgroundEnd();
				NkBackgroundEnd &f = FF();
				int32 n = 0;
				while (png[n] && n < 599) {
					f.path[n] = png[n];
					++n;
				}
				f.path[n] = 0;
				f.rgb = rgb;
				f.L = L;
				f.H = H;
				f.expo = expo;
				f.tanHalfV = tanHalfV;
				f.finition = end.Active();
				f.end = end;
				f.ok = true;
				f.thread = threading::NkThread([](void *) {
					NkBackgroundEnd &x = FF();
					if (x.finition) {
						const usize nn = (usize)x.L * (usize)x.H * 3u;
						for (usize i = 0; i < nn; ++i)
							x.rgb[i] *= x.expo;
						NkFinishingApply(x.end, x.rgb.Data(), x.L, x.H, x.tanHalfV);
						x.ok = WritePng(x.path, x.rgb, x.L, x.H, 1.f, true);
					} else
						x.ok = WritePng(x.path, x.rgb, x.L, x.H, x.expo, true);
				});
				f.active = true;
				return true;
			}

			// LE DEBRUITEUR : ondelette a trous a arretes preservees (Dammertz et al. 2010), sur
			// l'eclairement demodule, guide par normale, profondeur et variance de luminance.
			void Debruiter(NkVector<float32> &rgb, const NkVector<float32> &alb, const NkVector<float32> &nrm,
						   const NkVector<float32> &z, const NkVector<float32> &var, int32 L, int32 H,
						   bool rejeter) {
				const usize n = (usize)L * (usize)H;
				NkVector<float32> il, il2, va, va2;
				il.Resize(n * 3);
				il2.Resize(n * 3);
				va.Resize(n);
				va2.Resize(n);
				// (10/11/2026) le PLANCHER de la demodulation : 0,02 divisait par 50 la lumiere d'une surface
				// noire et brillante -- son reflet, qui ne doit rien a l'albedo, devenait un bruit enorme que
				// le filtre gardait. 0,08 (l'ordre du reflet speculaire dielectrique, F0 = 0,04, plus un peu de
				// diffus) le divise par 12. Le meme plancher sert a remoduler : l'image moyenne ne bouge pas.
				const float32 floorValue = rejeter ? 0.08f : 0.02f;
				// (13/11) NK_DEBRUIT_MUTATION=1 : la contre-epreuve du banc de nettete (outils\mesure_nettete.py) --
				// SANS demodulation (albedo pris a 1) : le detail des textures passe alors dans le filtre et s'y floute
				static const bool withoutDemod = env::GetEnvVar("NK_DEBRUIT_MUTATION") != nullptr;
				NkVector<float32> unite;
				if (withoutDemod) {
					unite.Resize(n * 3);
					for (usize i = 0; i < n * 3; ++i)
						unite[i] = 1.f;
				}
				const NkVector<float32> &A = withoutDemod ? unite : alb;
				for (usize i = 0; i < n; ++i) {
					for (int32 k = 0; k < 3; ++k)
						il[i * 3 + (usize)k] = rgb[i * 3 + (usize)k] / Max(A[i * 3 + (usize)k], floorValue);
					// la variance suit la demodulation (elle mesurait la luminance BRUTE : sur une surface
					// sombre, l'arret sur la luminance demodulee etait 1 / albedo^2 trop severe -- le filtre
					// n'y lissait presque rien)
					if (rejeter) {
						const float32 a = Max(Luminance(Mk(A[i * 3], A[i * 3 + 1], A[i * 3 + 2])), floorValue);
						va[i] = var[i] / (a * a);
					} else
						va[i] = var[i];
				}
				// (10/11/2026) LE REJET DES LUCIOLES avant le filtre : un pixel plus de 4 fois plus lumineux que
				// la moyenne de ses 8 voisins est ramene a ce plafond. Sur une surface sombre et brillante, le
				// reflet d'une baie tire par le lobe GGX allume un pixel sur cent ; demodule par un albedo
				// sombre, il devient un pic que le filtre a arretes preserve. Le filtre a trous le garde
				// sinon : sa ponderation de luminance le prend pour une arete.
				if (rejeter) {
					il2 = il;
					for (int32 y = 1; y + 1 < H; ++y)
						for (int32 x = 1; x + 1 < L; ++x) {
							const usize p = (usize)y * (usize)L + (usize)x;
							float32 m = 0.f;
							for (int32 j = -1; j <= 1; ++j)
								for (int32 i = -1; i <= 1; ++i)
									if (i != 0 || j != 0) {
										const usize q = (usize)(y + j) * (usize)L + (usize)(x + i);
										m += Luminance(Mk(il2[q * 3], il2[q * 3 + 1], il2[q * 3 + 2]));
									}
							m *= 1.f / 8.f;
							const float32 lp = Luminance(Mk(il2[p * 3], il2[p * 3 + 1], il2[p * 3 + 2]));
							const float32 plafond = 4.f * m + 1e-4f;
							// (10/11) une luciole est un pic NON CONVERGE (quelques echantillons sur des
							// centaines : erreur relative de la moyenne ~ 1) ; l'eclat d'une PAILLETTE au soleil
							// est un pic converge (une part stable des echantillons le voit : erreur < 0,3) --
							// on le garde. `var` : la variance de la moyenne (luminance brute).
							const float32 lb = Luminance(Mk(rgb[p * 3], rgb[p * 3 + 1], rgb[p * 3 + 2]));
							const bool converge = Root(var[p]) < 0.3f * Max(lb, 1e-8f);
							if (lp > plafond && !converge) {
								const float32 k = plafond / lp;
								il[p * 3] *= k;
								il[p * 3 + 1] *= k;
								il[p * 3 + 2] *= k;
							}
						}
				}
				const float32 h5[5] = {1.f / 16.f, 1.f / 4.f, 3.f / 8.f, 1.f / 4.f, 1.f / 16.f};
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				for (int32 it = 0; it < 5; ++it) {
					const int32 pas = 1 << it;
					auto line = [&](nk_size yy) {
						const int32 y = (int32)yy;
						for (int32 x = 0; x < L; ++x) {
							const usize p = (usize)y * (usize)L + (usize)x;
							const NkTracerV3 cp = Mk(il[p * 3], il[p * 3 + 1], il[p * 3 + 2]);
							const float32 lp = Luminance(cp);
							const NkTracerV3 np = Mk(nrm[p * 3], nrm[p * 3 + 1], nrm[p * 3 + 2]);
							const float32 zp = z[p];
							const float32 sl = 4.f * Root(Max(va[p], 0.f)) + 1e-4f;
							NkTracerV3 s{0.f, 0.f, 0.f};
							float32 ws = 0.f, vs = 0.f;
							for (int32 j = -2; j <= 2; ++j) {
								const int32 yq = y + j * pas;
								if (yq < 0 || yq >= H)
									continue;
								for (int32 i = -2; i <= 2; ++i) {
									const int32 xq = x + i * pas;
									if (xq < 0 || xq >= L)
										continue;
									const usize q = (usize)yq * (usize)L + (usize)xq;
									const NkTracerV3 cq = Mk(il[q * 3], il[q * 3 + 1], il[q * 3 + 2]);
									const NkTracerV3 nq = Mk(nrm[q * 3], nrm[q * 3 + 1], nrm[q * 3 + 2]);
									const float32 dn = Max(0.f, Dot(np, nq));
									float32 wn = dn * dn;
									wn = wn * wn;
									wn = wn * wn;
									wn = wn * wn; // dn^16
									const float32 wz =
										math::NkExp(-Abs(zp - z[q]) / Max(1e-3f, 0.03f * zp * (float32)pas));
									const float32 wl = math::NkExp(-Abs(lp - Luminance(cq)) / sl);
									const float32 w = h5[i + 2] * h5[j + 2] * wn * wz * wl;
									s = s + cq * w;
									ws += w;
									vs += w * w * va[q];
								}
							}
							const float32 inv = ws > 1e-12f ? 1.f / ws : 0.f;
							il2[p * 3] = ws > 1e-12f ? s.x * inv : cp.x;
							il2[p * 3 + 1] = ws > 1e-12f ? s.y * inv : cp.y;
							il2[p * 3 + 2] = ws > 1e-12f ? s.z * inv : cp.z;
							va2[p] = ws > 1e-12f ? vs * inv * inv : va[p];
						}
					};
					pool.ParallelFor((nk_size)H, line, (nk_size)4);
					pool.Join();
					for (usize i = 0; i < n * 3; ++i)
						il[i] = il2[i];
					for (usize i = 0; i < n; ++i)
						va[i] = va2[i];
				}
				for (usize i = 0; i < n; ++i)
					for (int32 k = 0; k < 3; ++k)
						rgb[i * 3 + (usize)k] = il[i * 3 + (usize)k] * Max(A[i * 3 + (usize)k], floorValue);
			}

			// (13/11/2026) UNE PASSE A-TROUS GUIDEE PAR LA VARIANCE (SVGF, Schied et al. 2017), en image fixe : `c` (n
			// x 3, eclairement demodule) et `v` (n, variance de la moyenne de sa luminance) filtres ensemble sur `iter`
			// iterations (pas 1, 2, 4...). La variance est PREFILTREE (gaussienne 3 x 3) a chaque iteration : l'arret
			// sur la luminance suivait sinon le bruit de son estimation, et le filtre laissait des plaques.
			void AtrousVariance(NkVector<float32> &c, NkVector<float32> &v, const NkVector<float32> &nrm,
								const NkVector<float32> &z, int32 L, int32 H, int32 iter, float32 sigmaL,
								int32 variancePasses, float32 planeTolerance, float32 varianceFloor, bool centeredSlope) {
				const usize n = (usize)L * (usize)H;
				NkVector<float32> c2, v2, vf, vt;
				// (31/12/2026) LE PLANCHER DE VARIANCE DE L'ARRET. La variance suivie d'une iteration a l'autre (somme w^2 v /
				// (somme w)^2) suppose des voisins independants ; apres la premiere iteration ils ne le sont plus : elle tombe
				// trop vite, l'arret sur la luminance se resserre et fige les plaques de bruit basse frequence. L'arret ne
				// descend pas sous varianceFloor fois la variance d'entree prefiltree (gardee a la premiere iteration).
				// 0 = le chemin d'avant, au bit.
				NkVector<float32> inputVariance;
				if (variancePasses > 1)
					vt.Resize(n);
				// (28/12/2026) LE POIDS DE PLAN. L'arret sur la profondeur d'avant (3 % de la distance par
				// pas) doit rester lache : sur un plafond vu rasant la distance change vite d'un pixel a l'autre. Du
				// coup deux plans PARALLELES proches (le dessous d'une poutre et le plafond 15 cm plus haut : meme
				// normale, 4 % d'ecart) se melangeaient, retenus seulement par l'arret sur la luminance, qui suit le
				// bruit : des salissures le long de la poutre. Ici on PREDIT l'inverse de la distance du voisin par sa
				// pente a l'ecran (sur un plan, 1/distance est presque lineaire en pixels) et on ecarte ce qui s'en
				// eloigne de plus de planeTolerance (relatif). 0 = le chemin d'avant, au bit.
				NkVector<float32> iz, gx, gy;
				if (planeTolerance > 0.f) {
					iz.Resize(n);
					gx.Resize(n);
					gy.Resize(n);
					for (usize i = 0; i < n; ++i)
						iz[i] = z[i] > 1e-6f ? 1.f / z[i] : 0.f;
					for (int32 y = 0; y < H; ++y)
						for (int32 x = 0; x < L; ++x) {
							const usize p = (usize)y * (usize)L + (usize)x;
							// la plus petite des deux differences (avant, arriere) : celle qui ne traverse pas une
							// arete
							const float32 xa = x + 1 < L ? iz[p + 1] - iz[p] : 0.f;
							const float32 xb = x > 0 ? iz[p] - iz[p - 1] : xa;
							const float32 ya = y + 1 < H ? iz[p + (usize)L] - iz[p] : 0.f;
							const float32 yb = y > 0 ? iz[p] - iz[p - (usize)L] : ya;
							gx[p] = (x + 1 < L && Abs(xa) < Abs(xb)) ? xa : xb;
							gy[p] = (y + 1 < H && Abs(ya) < Abs(yb)) ? ya : yb;
							// (31/12/2026) LA DIFFERENCE CENTREE quand les deux pentes s'accordent (a 50 % pres) : sur une
							// distance bruitee la plus petite des deux est biaisee vers zero, la prediction se trompe sur les
							// plans vus rasants et le noyau se resserre (mur : residu 2,31 -> 2,99) ; pres d'une arete les
							// pentes divergent et la plus petite reste. centeredSlope faux : le choix d'avant seul.
							if (centeredSlope && x + 1 < L && x > 0 && Abs(xa - xb) <= 0.5f * Max(Abs(xa), Abs(xb)))
								gx[p] = 0.5f * (xa + xb);
							if (centeredSlope && y + 1 < H && y > 0 && Abs(ya - yb) <= 0.5f * Max(Abs(ya), Abs(yb)))
								gy[p] = 0.5f * (ya + yb);
						}
				}
				c2.Resize(n * 3);
				v2.Resize(n);
				vf.Resize(n);
				const float32 h5[5] = {1.f / 16.f, 1.f / 4.f, 3.f / 8.f, 1.f / 4.f, 1.f / 16.f};
				const float32 g3[3] = {0.25f, 0.5f, 0.25f};
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				for (int32 it = 0; it < iter; ++it) {
					const int32 pas = 1 << it;
					for (int32 y = 0; y < H; ++y)
						for (int32 x = 0; x < L; ++x) {
							float32 s = 0.f, w = 0.f;
							for (int32 j = -1; j <= 1; ++j)
								for (int32 i = -1; i <= 1; ++i) {
									const int32 xq = x + i, yq = y + j;
									if (xq < 0 || yq < 0 || xq >= L || yq >= H)
										continue;
									const float32 k = g3[i + 1] * g3[j + 1];
									s += k * v[(usize)yq * (usize)L + (usize)xq];
									w += k;
								}
							vf[(usize)y * (usize)L + (usize)x] = s / w;
						}
					// (28/12/2026) la variance prefiltree PLUS LARGE (variancePasses passes de la meme
					// gaussienne 3 x 3 : une binomiale de 2 x passes + 1 pixels). A 128 echantillons l'estimation de la
					// variance est elle-meme bruitee d'un pixel a l'autre : l'arret sur la luminance s'ouvre et se
					// ferme par plaques. 1 passe = le chemin d'avant, au bit.
					for (int32 pass = 1; pass < variancePasses; ++pass) {
						for (usize i = 0; i < n; ++i)
							vt[i] = vf[i];
						for (int32 y = 0; y < H; ++y)
							for (int32 x = 0; x < L; ++x) {
								float32 s = 0.f, w = 0.f;
								for (int32 j = -1; j <= 1; ++j)
									for (int32 i = -1; i <= 1; ++i) {
										const int32 xq = x + i, yq = y + j;
										if (xq < 0 || yq < 0 || xq >= L || yq >= H)
											continue;
										const float32 k = g3[i + 1] * g3[j + 1];
										s += k * vt[(usize)yq * (usize)L + (usize)xq];
										w += k;
									}
								vf[(usize)y * (usize)L + (usize)x] = s / w;
							}
					}
					// (31/12/2026) la variance d'entree, prefiltree comme vf, gardee une fois pour le plancher de l'arret
					if (it == 0 && varianceFloor > 0.f) {
						inputVariance.Resize(n);
						for (usize i = 0; i < n; ++i)
							inputVariance[i] = vf[i];
					}
					auto line = [&](nk_size yy) {
						const int32 y = (int32)yy;
						for (int32 x = 0; x < L; ++x) {
							const usize p = (usize)y * (usize)L + (usize)x;
							const NkTracerV3 cp = Mk(c[p * 3], c[p * 3 + 1], c[p * 3 + 2]);
							const float32 lp = Luminance(cp);
							const NkTracerV3 np = Mk(nrm[p * 3], nrm[p * 3 + 1], nrm[p * 3 + 2]);
							const float32 zp = z[p];
							// const float32 sl = sigmaL * Root(Max(vf[p], 0.f)) + 1e-4f; (31/12/2026) avant le plancher
							float32 stopVariance = Max(vf[p], 0.f);
							if (varianceFloor > 0.f)
								stopVariance = Max(stopVariance, varianceFloor * inputVariance[p]);
							const float32 sl = sigmaL * Root(stopVariance) + 1e-4f;
							NkTracerV3 s{0.f, 0.f, 0.f};
							float32 ws = 0.f, vs = 0.f;
							for (int32 j = -2; j <= 2; ++j) {
								const int32 yq = y + j * pas;
								if (yq < 0 || yq >= H)
									continue;
								for (int32 i = -2; i <= 2; ++i) {
									const int32 xq = x + i * pas;
									if (xq < 0 || xq >= L)
										continue;
									const usize q = (usize)yq * (usize)L + (usize)xq;
									const NkTracerV3 cq = Mk(c[q * 3], c[q * 3 + 1], c[q * 3 + 2]);
									const NkTracerV3 nq = Mk(nrm[q * 3], nrm[q * 3 + 1], nrm[q * 3 + 2]);
									const float32 dn = Max(0.f, Dot(np, nq));
									float32 wn = dn * dn;
									wn = wn * wn;
									wn = wn * wn;
									wn = wn * wn;
									wn = wn * wn; // dn^32
									const float32 wz =
										math::NkExp(-Abs(zp - z[q]) / Max(1e-3f, 0.03f * zp * (float32)pas));
									const float32 wl = math::NkExp(-Abs(lp - Luminance(cq)) / sl);
									// const float32 wt = h5[i + 2] * h5[j + 2] * wn * wz * wl; avant le poids de plan
									float32 wp = 1.f;
									if (planeTolerance > 0.f) {
										const float32 predicted =
											iz[p] + gx[p] * (float32)(i * pas) + gy[p] * (float32)(j * pas);
										wp = math::NkExp(-Abs(iz[q] - predicted) / Max(1e-12f, planeTolerance * iz[p]));
									}
									const float32 wt = h5[i + 2] * h5[j + 2] * wn * wz * wl * wp;
									s = s + cq * wt;
									ws += wt;
									vs += wt * wt * v[q];
								}
							}
							const float32 inv = ws > 1e-12f ? 1.f / ws : 0.f;
							c2[p * 3] = ws > 1e-12f ? s.x * inv : cp.x;
							c2[p * 3 + 1] = ws > 1e-12f ? s.y * inv : cp.y;
							c2[p * 3 + 2] = ws > 1e-12f ? s.z * inv : cp.z;
							v2[p] = ws > 1e-12f ? vs * inv * inv : v[p];
						}
					};
					pool.ParallelFor((nk_size)H, line, (nk_size)4);
					pool.Join();
					for (usize i = 0; i < n * 3; ++i)
						c[i] = c2[i];
					for (usize i = 0; i < n; ++i)
						v[i] = v2[i];
				}
			}

			void Debruiter2(NkVector<float32> &rgb, const NkVector<float32> &dir, const NkVector<float32> &alb,
							const NkVector<float32> &nrm, const NkVector<float32> &z, const NkVector<float32> &var,
							const NkVector<float32> &varI, int32 L, int32 H) {
				const usize n = (usize)L * (usize)H;
				const float32 pl = 0.08f; // le plancher de la demodulation (Debruiter : surfaces noires et brillantes)
				NkVector<float32> cD, cI, vD, vI, cI0;
				cD.Resize(n * 3);
				cI.Resize(n * 3);
				vD.Resize(n);
				vI.Resize(n);
				for (usize i = 0; i < n; ++i) {
					for (int32 k = 0; k < 3; ++k) {
						const float32 a = Max(alb[i * 3 + (usize)k], pl);
						const float32 d = dir[i * 3 + (usize)k];
						cD[i * 3 + (usize)k] = d / a;
						cI[i * 3 + (usize)k] = Max(0.f, rgb[i * 3 + (usize)k] - d) / a;
					}
					const float32 la = Max(Luminance(Mk(alb[i * 3], alb[i * 3 + 1], alb[i * 3 + 2])), pl);
					vI[i] = varI[i] / (la * la);
					vD[i] = Max(0.f, var[i] - varI[i]) / (la * la);
				}
				// les lucioles de l'indirect, avant le filtre
				cI0 = cI;
				// (28/12/2026) banc : NK_DEBRUIT_SANS_ECRETAGE=1 coupe l'ecretage (mesure de sa part)
				const bool clampFireflies = env::GetEnvVar("NK_DEBRUIT_SANS_ECRETAGE") == nullptr;
				for (int32 y = 1; clampFireflies && y + 1 < H; ++y)
					for (int32 x = 1; x + 1 < L; ++x) {
						const usize p = (usize)y * (usize)L + (usize)x;
						float32 m = 0.f;
						for (int32 j = -1; j <= 1; ++j)
							for (int32 i = -1; i <= 1; ++i)
								if (i != 0 || j != 0) {
									const usize q = (usize)(y + j) * (usize)L + (usize)(x + i);
									m += Luminance(Mk(cI0[q * 3], cI0[q * 3 + 1], cI0[q * 3 + 2]));
								}
						m *= 1.f / 8.f;
						const float32 lp = Luminance(Mk(cI0[p * 3], cI0[p * 3 + 1], cI0[p * 3 + 2]));
						const float32 plafond = 4.f * m + 1e-4f;
						const bool converge = Root(vI[p]) < 0.3f * Max(lp, 1e-8f);
						if (lp > plafond && !converge) {
							const float32 k = plafond / lp;
							cI[p * 3] *= k;
							cI[p * 3 + 1] *= k;
							cI[p * 3 + 2] *= k;
							vI[p] *= k * k;
						}
					}
				// AtrousVariance(cI, vI, nrm, z, L, H, 5, 4.f); (28/12/2026) avant : 5 iterations, arret 4, en dur
				// (28/12/2026) LES TACHES DU PLAFOND (Rodolf : « le denoising laisse encore des tache sur le
				// plafon ») : le nombre d'iterations de l'indirect et son arret sur la luminance se reglent pour le
				// banc (NK_DEBRUIT_ITER_INDIRECT=1..8, NK_DEBRUIT_SIGMA_INDIRECT=<reel>) ; le defaut est pose plus bas,
				// mesure.
				int32 iterIndirect = kDenoiseIndirectIterations;
				float32 sigmaIndirect = kDenoiseIndirectSigma;
				if (const char *v = env::GetEnvVar("NK_DEBRUIT_ITER_INDIRECT"))
					if (v[0] >= '1' && v[0] <= '8' && v[1] == 0)
						iterIndirect = (int32)(v[0] - '0');
				if (const char *v = env::GetEnvVar("NK_DEBRUIT_SIGMA_INDIRECT")) {
					// un reel simple « e[.d] » (banc) : pas d'analyseur de la bibliotheque standard ici
					float32 x = 0.f, f = 0.1f;
					int32 k = 0;
					for (; v[k] >= '0' && v[k] <= '9'; ++k)
						x = x * 10.f + (float32)(v[k] - '0');
					if (v[k] == '.')
						for (++k; v[k] >= '0' && v[k] <= '9'; ++k, f *= 0.1f)
							x += f * (float32)(v[k] - '0');
					if (x > 0.f)
						sigmaIndirect = x;
				}
				int32 variancePasses = kDenoiseIndirectVariancePasses;
				if (const char *v = env::GetEnvVar("NK_DEBRUIT_VAR_PASSES"))
					if (v[0] >= '1' && v[0] <= '9' && v[1] == 0)
						variancePasses = (int32)(v[0] - '0');
				// AtrousVariance(cI, vI, nrm, z, L, H, iterIndirect, sigmaIndirect); avant la variance elargie
				// NK_DEBRUIT_PLAN=<pour mille> : la tolerance du poids de plan (0 = coupe : la contre-epreuve)
				float32 planeTolerance = kDenoiseIndirectPlaneTolerance;
				if (const char *v = env::GetEnvVar("NK_DEBRUIT_PLAN")) {
					int32 k = 0, m = 0;
					for (; v[k] >= '0' && v[k] <= '9' && k < 4; ++k)
						m = m * 10 + (int32)(v[k] - '0');
					if (k > 0 && v[k] == 0)
						planeTolerance = 0.001f * (float32)m;
				}
				// AtrousVariance(cI, vI, nrm, z, L, H, iterIndirect, sigmaIndirect, variancePasses); avant le poids de
				// plan
				// (31/12/2026) banc : NK_DEBRUIT_PLANCHER_VAR=<pour cent> (le plancher de variance de l'arret ; 0 = coupe, la
				// contre-epreuve) ; NK_DEBRUIT_PENTE_CENTREE=1 : la pente centree du poids de plan (refutee le 31/12, en option)
				float32 varianceFloor = kDenoiseIndirectVarianceFloor;
				if (const char *v = env::GetEnvVar("NK_DEBRUIT_PLANCHER_VAR")) {
					int32 k = 0, m = 0;
					for (; v[k] >= '0' && v[k] <= '9' && k < 4; ++k)
						m = m * 10 + (int32)(v[k] - '0');
					if (k > 0 && v[k] == 0)
						varianceFloor = 0.01f * (float32)m;
				}
				// const bool centeredSlope = kDenoiseIndirectCenteredSlope && env::GetEnvVar("NK_DEBRUIT_PENTE_MIN") == nullptr;
				// (31/12/2026) avant la refutation : la pente centree etait le defaut du poids de plan
				const bool centeredSlope = kDenoiseIndirectCenteredSlope || env::GetEnvVar("NK_DEBRUIT_PENTE_CENTREE") != nullptr;
				// AtrousVariance(cI, vI, nrm, z, L, H, iterIndirect, sigmaIndirect, variancePasses, planeTolerance); avant
				// le plancher de variance et la pente centree
				AtrousVariance(cI, vI, nrm, z, L, H, iterIndirect, sigmaIndirect, variancePasses, planeTolerance, varianceFloor,
							   centeredSlope);
				AtrousVariance(cD, vD, nrm, z, L, H, 2, 4.f);
				for (usize i = 0; i < n; ++i)
					for (int32 k = 0; k < 3; ++k)
						rgb[i * 3 + (usize)k] =
							(cD[i * 3 + (usize)k] + cI[i * 3 + (usize)k]) * Max(alb[i * 3 + (usize)k], pl);
			}
		} // namespace pt_interne

	} // namespace renderer
} // namespace nkentseu
