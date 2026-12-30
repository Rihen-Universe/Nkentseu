/**
 * @file NkPathTracerAccumulate.cpp
 * @brief Traceur de chemins : tampons, passes d'échantillons et accumulation temporelle.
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

			// (13/11) UN PIXEL CONVERGE : au moins `adaptMin` echantillons, et l'erreur type de sa moyenne (luminance)
			// sous `adaptSeuil` fois sa luminance -- un plancher `adaptFloor` (une fraction de la luminance moyenne
			// de l'image, posee apres les premieres passes) pour que le noir ne reclame pas d'echantillons sans fin
			bool PixelConverge(const float32 *sum3, float32 luminance2, float32 nb, const NkTcSettings &r) {
				if (nb < (float32)r.adaptMin || nb <= 0.f)
					return false;
				const float32 m = Luminance(Mk(sum3[0], sum3[1], sum3[2])) / nb;
				const float32 v = Max(0.f, luminance2 / nb - m * m) / nb;
				return Root(v) <= r.adaptThreshold * Max(m, r.adaptFloor);
			}

			void Passe(const NkTracerScene &g, const NkTcCamera &cam, const NkTcSettings &r, NkBuffers &tb, int32 sppPasse,
					   int32 seed, uint64 &rays) {
				const int32 L = cam.L, H = cam.H;
				const NkTracerV3 eye = Mk(cam.eye[0], cam.eye[1], cam.eye[2]);
				const NkTracerV3 fw = Norm(Mk(cam.target[0], cam.target[1], cam.target[2]) - eye);
				const NkTracerV3 rt = Norm(Cross(fw, NkTracerV3{0.f, 1.f, 0.f}));
				const NkTracerV3 up = Cross(rt, fw);
				const float32 th = 18.f / Max(1.f, cam.focaleMM); // tan du demi-angle vertical
				const float32 asp = (float32)L / (float32)H;
				// (13/11) LA PROFONDEUR DE CHAMP : lentille mince de rayon focale / (2 N), plan net a `mise` le long de
				// l'axe ; 0 : le stenope d'avant (aucun tirage aleatoire en plus : l'image d'avant au pixel)
				const float32 lensRadius = cam.aperture > 0.f ? (cam.focaleMM * 1e-3f) / (2.f * cam.aperture) : 0.f;
				const NkTracerV3 towardTarget = Mk(cam.target[0], cam.target[1], cam.target[2]) - eye;
				const float32 mise =
					cam.miseAuPoint > 0.f ? cam.miseAuPoint : math::NkSqrt(Dot(towardTarget, towardTarget));
				const float32 az = g.s.soleilDir[1];
				(void)az;
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				NkVector<uint64> rl, rn, rno, rtr;
				rl.Resize((usize)H);
				rn.Resize((usize)H);
				rno.Resize((usize)H);
				rtr.Resize((usize)H);
				auto line = [&](nk_size yy) {
					const int32 y = (int32)yy;
					NkCtx c;
					c.r = &r;
					c.soleil = Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]);
					c.soleilE = Mk(g.s.sunColor[0], g.s.sunColor[1], g.s.sunColor[2]) * g.s.soleilE;
					c.cosSoleil = g.s.sunCosHalfAngle; // (03/12/2026) le type de ciel ; avant 0.99998918f // demi-angle
													   // 0,2665 deg
					c.rays = 0;
					c.nonFinis = 0;
					tNodes = 0;
					tTris = 0;
					const bool packets = tb.active.Size() == (usize)L * (usize)H; // (18/12) le grain par paquets
					for (int32 x = 0; x < L; ++x) {
						const usize p = (usize)y * (usize)L + (usize)x;
						// (13/11) L'ECHANTILLONNAGE ADAPTATIF : un pixel CONVERGE ne recoit plus d'echantillons (le
						// meme critere que le nuanceur : PixelConverge)
						// (18/12/2026) PAR PAQUETS : le masque pose ENTRE deux paquets (NkAdMask,
						// NkZonesReglage.h) decide ; sans lui, le critere par echantillon d'avant
						if (packets ? tb.active[p] == 0
									: (r.adaptThreshold > 0.f &&
									   PixelConverge(tb.sum.Data() + p * 3, tb.luminance2[p], tb.nb[p], r)))
							continue;
						NkRng rng{Blend(((uint64)p << 20) ^ ((uint64)seed * 0x9E3779B97F4A7C15ULL) ^ 0x1234567ULL)};
						float32 packetLuminance =
							0.f; // (18/12) la somme des luminances du paquet (lue en mode paquets seulement)
						for (int32 sm = 0; sm < sppPasse; ++sm) {
							const float32 px = ((float32)x + rng.F()) / (float32)L * 2.f - 1.f;
							const float32 py = 1.f - ((float32)y + rng.F()) / (float32)H * 2.f;
							NkTracerV3 d = Norm(fw + rt * (px * th * asp) + up * (py * th));
							NkTracerV3 o = eye;
							if (lensRadius > 0.f) {
								// le point net du rayon central, puis un point de la lentille (disque concentrique,
								// Shirley et Chiu 1997 : pas de tassement au centre) ; le meme calcul que le nuanceur
								const NkTracerV3 pf = eye + d * (mise / Dot(d, fw));
								const float32 ua = 2.f * rng.F() - 1.f, ub = 2.f * rng.F() - 1.f;
								float32 lr = 0.f, lphi = 0.f;
								if (Abs(ua) > Abs(ub)) {
									lr = ua;
									lphi = 0.78539816f * (ub / ua);
								} else if (ub != 0.f) {
									lr = ub;
									lphi = 1.57079633f - 0.78539816f * (ua / ub);
								}
								o = eye + rt * (lr * math::NkCos(lphi) * lensRadius) +
									up * (lr * math::NkSin(lphi) * lensRadius);
								d = Norm(pf - o);
							}
							NkTracerV3 a{1.f, 1.f, 1.f}, nn{0.f, 1.f, 0.f}, dirc{0.f, 0.f, 0.f};
							float32 zz = 1e4f;
							NkTracerV3 Lc = Path(g, c, o, d, rng, a, nn, zz, &dirc);
							// un echantillon non fini (NaN, infini) est ecarte et compte : sinon il noircit
							// le pixel apres le rendu des tons (points noirs lus sur `tc1`)
							if (!(Lc.x == Lc.x && Lc.y == Lc.y && Lc.z == Lc.z) || Lc.x > 1e20f || Lc.y > 1e20f ||
								Lc.z > 1e20f) {
								Lc = NkTracerV3{0.f, 0.f, 0.f};
								dirc = NkTracerV3{0.f, 0.f, 0.f};
								++c.nonFinis;
							}
							if (!(dirc.x == dirc.x && dirc.y == dirc.y && dirc.z == dirc.z))
								dirc = NkTracerV3{0.f, 0.f, 0.f};
							// (13/11) LES LUCIOLES : la part indirecte de l'echantillon ecretee a `ecretage` (le ciel
							// vu apres un rebond y echappait) -- comme le nuanceur
							if (r.regulariser) {
								const NkTracerV3 ci = Lc - dirc;
								const float32 li0 = Luminance(ci);
								if (li0 > r.ecretage)
									Lc = dirc + ci * (r.ecretage / li0);
							}
							// (13/11) le direct, le carre de la luminance indirecte, le nombre d'echantillons du pixel
							tb.dir[p * 3] += dirc.x;
							tb.dir[p * 3 + 1] += dirc.y;
							tb.dir[p * 3 + 2] += dirc.z;
							{
								const float32 li = Luminance(Lc) - Luminance(dirc);
								tb.li2[p] += li * li;
							}
							tb.nb[p] += 1.f;
							tb.sum[p * 3] += Lc.x;
							tb.sum[p * 3 + 1] += Lc.y;
							tb.sum[p * 3 + 2] += Lc.z;
							tb.alb[p * 3] += a.x;
							tb.alb[p * 3 + 1] += a.y;
							tb.alb[p * 3 + 2] += a.z;
							tb.nrm[p * 3] += nn.x;
							tb.nrm[p * 3 + 1] += nn.y;
							tb.nrm[p * 3 + 2] += nn.z;
							tb.z[p] += zz;
							const float32 l = Luminance(Lc);
							tb.luminance2[p] += l * l;
							packetLuminance += l;
						}
						if (packets)
							NkAdAddPacket(tb.packets[p], packetLuminance, sppPasse);
					}
					rl[(usize)y] = c.rays;
					rn[(usize)y] = c.nonFinis;
					rno[(usize)y] = tNodes;
					rtr[(usize)y] = tTris;
				};
				// NK_TRACEUR_SERIE=1 : un seul fil (mesure : le gain du parallele, et la cadence d'UN fil)
				static const char *sSerie = env::GetEnvVar("NK_TRACEUR_SERIE");
				if (sSerie && sSerie[0] == '1') {
					for (int32 y = 0; y < H; ++y)
						line((nk_size)y);
				} else {
					pool.ParallelFor((nk_size)H, line, (nk_size)1);
					pool.Join();
				}
				for (usize i = 0; i < rl.Size(); ++i) {
					rays += rl[i];
					gNonFinis += rn[i];
					gNodes += rno[i];
					gTriangles += rtr[i];
				}
				tb.spp += sppPasse;
			}

			void InitTampons(NkBuffers &tb, int32 L, int32 H) {
				const usize n = (usize)L * (usize)H;
				tb.sum.Resize(n * 3);
				tb.alb.Resize(n * 3);
				tb.nrm.Resize(n * 3);
				tb.z.Resize(n);
				tb.luminance2.Resize(n);
				for (usize i = 0; i < n * 3; ++i) {
					tb.sum[i] = 0.f;
					tb.alb[i] = 0.f;
					tb.nrm[i] = 0.f;
				}
				for (usize i = 0; i < n; ++i) {
					tb.z[i] = 0.f;
					tb.luminance2[i] = 0.f;
				}
				tb.dir.Resize(n * 3);
				tb.li2.Resize(n);
				tb.nb.Resize(n);
				for (usize i = 0; i < n * 3; ++i)
					tb.dir[i] = 0.f;
				for (usize i = 0; i < n; ++i)
					tb.li2[i] = tb.nb[i] = 0.f;
				tb.spp = 0;
			}

			// moyenne ; variance de la moyenne (luminance)
			// (13/11) le nombre d'echantillons DE CHAQUE PIXEL quand il est compte (echantillonnage adaptatif) ; la
			// part DIRECTE (moyenne) et la variance de la moyenne de la luminance INDIRECTE
			void Moyennes(const NkBuffers &tb, int32 L, int32 H, NkVector<float32> &rgb, NkVector<float32> &alb,
						  NkVector<float32> &nrm, NkVector<float32> &z, NkVector<float32> &var, NkVector<float32> &dir,
						  NkVector<float32> &varI) {
				const usize n = (usize)L * (usize)H;
				const float32 invG = 1.f / (float32)(tb.spp > 0 ? tb.spp : 1);
				const bool count = tb.nb.Size() == n;
				rgb.Resize(n * 3);
				alb.Resize(n * 3);
				nrm.Resize(n * 3);
				z.Resize(n);
				var.Resize(n);
				dir.Resize(n * 3);
				varI.Resize(n);
				// (24/11/2026, film-final-maison) PAR LIGNES SUR LE GROUPE DE FILS : 294 ms par image sur un seul fil
				// (le film trace, 1920 x 1080), dans le fil du rendu. Chaque pixel se calcule seul, avec les memes
				// operations : la meme valeur au bit. NK_TRACEUR_MOYENNES_BANC=1 : a la premiere image, la boucle d'un
				// seul fil d'avant refait tout et les sept tampons sont compares octet pour octet (« [traceur] BANC
				// MOYENNES ») ; NK_TRACEUR_MOYENNES_MUTATION=1, la contre-epreuve : la derniere ligne oubliee par les
				// fils (ROUGE attendu).
				auto pixel = [&](usize i) {
					const float32 inv = (count && tb.nb[i] > 0.f) ? 1.f / tb.nb[i] : invG;
					for (int32 k = 0; k < 3; ++k) {
						rgb[i * 3 + (usize)k] = tb.sum[i * 3 + (usize)k] * inv;
						alb[i * 3 + (usize)k] = tb.alb[i * 3 + (usize)k] * inv;
						dir[i * 3 + (usize)k] = tb.dir.Size() == n * 3 ? tb.dir[i * 3 + (usize)k] * inv : 0.f;
					}
					{
						const float32 mi = Luminance(Mk(rgb[i * 3] - dir[i * 3], rgb[i * 3 + 1] - dir[i * 3 + 1],
												  rgb[i * 3 + 2] - dir[i * 3 + 2]));
						varI[i] = tb.li2.Size() == n ? Max(0.f, tb.li2[i] * inv - mi * mi) * inv : 0.f;
					}
					const NkTracerV3 nn = Norm(Mk(tb.nrm[i * 3], tb.nrm[i * 3 + 1], tb.nrm[i * 3 + 2]));
					nrm[i * 3] = nn.x;
					nrm[i * 3 + 1] = nn.y;
					nrm[i * 3 + 2] = nn.z;
					z[i] = tb.z[i] * inv;
					const float32 m = Luminance(Mk(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2]));
					var[i] = Max(0.f, tb.luminance2[i] * inv - m * m) * inv;
				};
				static const char *sMut = env::GetEnvVar("NK_TRACEUR_MOYENNES_MUTATION");
				const nk_size lines = (nk_size)(H > 0 ? H : 0) - ((sMut && sMut[0] == '1' && H > 0) ? 1u : 0u);
				auto line = [&](nk_size yy) {
					const usize i0 = (usize)yy * (usize)L;
					for (usize i = i0; i < i0 + (usize)L; ++i)
						pixel(i);
				};
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				pool.ParallelFor(lines, line, (nk_size)4);
				pool.Join();
				static const char *sBench = env::GetEnvVar("NK_TRACEUR_MOYENNES_BANC");
				static bool benchDone = false;
				if (sBench && sBench[0] == '1' && !benchDone) {
					benchDone = true;
					const NkVector<float32> p[7] = {rgb, alb, nrm, z, var, dir, varI};
					for (usize i = 0; i < n; ++i) // la boucle d'avant, un seul fil
						pixel(i);
					const NkVector<float32> *s[7] = {&rgb, &alb, &nrm, &z, &var, &dir, &varI};
					int32 different = 0;
					for (int32 k = 0; k < 7; ++k)
						if (p[k].Size() != s[k]->Size() ||
							(p[k].Size() > 0u && memory::NkMemCompare(p[k].Data(), s[k]->Data(),
																	  (nk_size)(p[k].Size() * sizeof(float32))) != 0))
							++different;
					NkPrintfOutput("[traceur] BANC MOYENNES : par lignes sur les fils = la boucle d'un seul fil, octet "
								   "pour octet (%d tampon(s) "
								   "different(s) sur 7, %d x %d)%s -> %s\n",
								   (int)different, (int)L, (int)H,
								   (sMut && sMut[0] == '1') ? " (MUTATION : la derniere ligne oubliee)" : "",
								   different == 0 ? "VERT" : "ROUGE");
				}
			}

			// le repere de Passe (le meme rayon que le nuanceur), au centre du pixel
			NkTracerCameraFrame Frame(const NkTcCamera &cam) {
				NkTracerCameraFrame c;
				c.eye = Mk(cam.eye[0], cam.eye[1], cam.eye[2]);
				c.fw = Norm(Mk(cam.target[0], cam.target[1], cam.target[2]) - c.eye);
				c.rt = Norm(Cross(c.fw, NkTracerV3{0.f, 1.f, 0.f}));
				c.up = Cross(c.rt, c.fw);
				c.th = 18.f / Max(1.f, cam.focaleMM);
				c.L = cam.L;
				c.H = cam.H;
				c.asp = (float32)cam.L / (float32)(cam.H > 0 ? cam.H : 1);
				return c;
			}

			NkTracerHistory &Hist() {
				static NkTracerHistory h;
				return h;
			}

			// `cour` (les sommes de l'image, camera `cam`) recoit l'historique `h` (camera `camH`), au poids `poids`.
			// `mutation` : la contre-epreuve du banc (le meme pixel, sans reprojection).
			NkTemporalSummary BlendHistory(const NkTcCamera &cam, const NkBuffers &h, const NkTcCamera &camH,
										 float32 weights, bool mutation, NkBuffers &cour) {
				NkTemporalSummary b;
				const NkTracerCameraFrame c = Frame(cam), p = Frame(camH);
				const int32 L = cam.L, H = cam.H;
				NkVector<float32> perLine; // par ligne : pixels hors ciel, pixels avec historique, somme des gains
				perLine.Resize((usize)H * 3);
				auto line = [&](nk_size yy) {
					const int32 y = (int32)yy;
					float32 seen = 0.f, withIt = 0.f, gains = 0.f;
					float32 acc[kChannels];
					float32 cq[kChannels];
					for (int32 x = 0; x < L; ++x) {
						const usize i = (usize)y * (usize)L + (usize)x;
						const float32 nbc = cour.nb[i];
						if (nbc <= 0.f)
							continue;
						const float32 zc = cour.z[i] / nbc;
						if (zc >= kZCiel)
							continue;
						seen += 1.f;
						const NkTracerV3 X = c.eye + PixelRadius(c, (float32)x, (float32)y) * zc;
						const NkTracerV3 nc = Norm(Mk(cour.nrm[i * 3], cour.nrm[i * 3 + 1], cour.nrm[i * 3 + 2]));
						const NkTracerV3 v = X - p.eye;
						const float32 dist = Root(Dot(v, v));
						float32 xq = (float32)x, yq = (float32)y;
						if (!mutation) {
							const float32 zf = Dot(v, p.fw);
							if (zf < 1e-3f)
								continue;
							const float32 u = Dot(v, p.rt) / (zf * p.th * p.asp);
							const float32 w = Dot(v, p.up) / (zf * p.th);
							xq = (u + 1.f) * 0.5f * (float32)L - 0.5f;
							yq = (1.f - w) * 0.5f * (float32)H - 0.5f;
						}
						const int32 x0 = (int32)math::NkFloor(xq), y0 = (int32)math::NkFloor(yq);
						const float32 fx = xq - (float32)x0, fy = yq - (float32)y0;
						for (int32 k = 0; k < kChannels; ++k)
							acc[k] = 0.f;
						float32 sw = 0.f;
						for (int32 j = 0; j < 2; ++j)
							for (int32 ii = 0; ii < 2; ++ii) {
								const int32 tx = x0 + ii, ty = y0 + j;
								if (tx < 0 || ty < 0 || tx >= L || ty >= H)
									continue;
								const float32 wb = (ii ? fx : 1.f - fx) * (j ? fy : 1.f - fy);
								if (wb <= 1e-6f)
									continue;
								const usize q = (usize)ty * (usize)L + (usize)tx;
								const float32 nbq = h.nb[q];
								if (nbq <= 0.f)
									continue;
								const float32 zq = h.z[q] / nbq;
								if (zq >= kZCiel)
									continue;
								// le MEME point : sur le plan tangent du pixel (1 cm + 1 % de la distance) et de meme
								// orientation -- un objet passe devant, ou un bord decouvert, ne donne rien
								const NkTracerV3 Xq = p.eye + PixelRadius(p, (float32)tx, (float32)ty) * zq;
								if (Abs(Dot(Xq - X, nc)) > 0.01f * dist + 0.01f)
									continue;
								const NkTracerV3 nq = Norm(Mk(h.nrm[q * 3], h.nrm[q * 3 + 1], h.nrm[q * 3 + 2]));
								if (Dot(nq, nc) < 0.9f)
									continue;
								ReadChannels(h, q, cq);
								for (int32 k = 0; k < kChannels; ++k)
									acc[k] += wb * cq[k];
								sw += wb;
							}
						if (sw < 0.25f)
							continue;
						const float32 inv = 1.f / sw;
						for (int32 k = 0; k < kChannels; ++k)
							acc[k] *= inv;
						const float32 nbh = acc[14];
						if (nbh <= 0.f)
							continue;
						// le reflet qui glisse, la lampe qui change : la moyenne de l'historique s'ecarte de celle de
						// l'image au-dela de son bruit (3 erreurs types + 5 %) -> son poids baisse d'autant
						const float32 lc = Luminance(Mk(cour.sum[i * 3], cour.sum[i * 3 + 1], cour.sum[i * 3 + 2])) / nbc;
						const float32 lh = Luminance(Mk(acc[0], acc[1], acc[2])) / nbh;
						float32 sc = Root(Max(0.f, cour.luminance2[i] / nbc - lc * lc) / nbc);
						// (24/11/2026 22 h, film-final-maison) NK_TRACEUR_TEMPOREL_TOL=2 : LA TOLERANCE SANS BIAIS. A
						// peu d'echantillons, la lumiere indirecte est une loi tres dissymetrique (beaucoup de chemins
						// sombres, quelques chemins tres clairs) : une image qui n'a tire aucun chemin clair a une
						// moyenne BASSE et un ecart type SOUS-ESTIME -> l'historique (plus clair, juste) est rejete ;
						// une image qui en a tire un a un ecart type grand -> l'historique est garde. Le rejet penche
						// vers le sombre : mesure du 24/11 (cuisine, memes cameras) : 32 ech. + historique 0,8 = 82,4
						// niveaux, sans historique 97,1, reference 95,4 ; et le mur texture fourmille (le rejet change
						// d'une image a l'autre). Remede : l'erreur type de l'image avec la PLUS GRANDE des deux
						// variances par echantillon (image, historique), plus celle de l'historique. Sans la variable :
						// la tolerance d'avant.
						static const char *sTol = env::GetEnvVar("NK_TRACEUR_TEMPOREL_TOL");
						if (sTol && sTol[0] == '2') {
							const float32 vc = Max(0.f, cour.luminance2[i] / nbc - lc * lc);
							const float32 vh = Max(0.f, acc[12] / nbh - lh * lh);
							sc = Root(Max(vc, vh) / nbc + vh / nbh);
						}
						const float32 tol = 3.f * sc + 0.05f * lc + 1e-4f;
						const float32 ec = Abs(lh - lc);
						float32 a = weights;
						if (ec > tol)
							a *= tol / ec;
						if (a * nbh > kHistMax * nbc)
							a = kHistMax * nbc / nbh;
						AddChannels(cour, i, acc, a);
						cour.z[i] += a * nbh * zc; // la profondeur reste celle de l'image (vue d'ici)
						withIt += 1.f;
						gains += a * nbh / nbc;
					}
					perLine[(usize)y * 3] = seen;
					perLine[(usize)y * 3 + 1] = withIt;
					perLine[(usize)y * 3 + 2] = gains;
				};
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				pool.ParallelFor((nk_size)H, line, (nk_size)4);
				pool.Join();
				float64 seen = 0.0, withIt = 0.0, gains = 0.0;
				for (int32 y = 0; y < H; ++y) {
					seen += perLine[(usize)y * 3];
					withIt += perLine[(usize)y * 3 + 1];
					gains += perLine[(usize)y * 3 + 2];
				}
				b.shareWith = seen > 0.0 ? (float32)(withIt / seen) : 0.f;
				b.gain = withIt > 0.0 ? (float32)(gains / withIt) : 0.f;
				return b;
			}

			// un saut de camera (une coupe) : plus de 0,5 m, plus de 10 degres ou une autre focale -- l'historique
			// tombe
			bool SautCamera(const NkTcCamera &a, const NkTcCamera &b) {
				const NkTracerCameraFrame ra = Frame(a), rb = Frame(b);
				const NkTracerV3 d = ra.eye - rb.eye;
				return Dot(d, d) > 0.25f || Dot(ra.fw, rb.fw) < 0.985f ||
					   Abs(a.focaleMM - b.focaleMM) > 0.05f * Max(1.f, a.focaleMM);
			}

			// L'historique pour la vue `cam` : vrai si `sortie` (l'image + l'historique reprojete) remplace l'image.
			// Sans `temporel`, l'historique tombe (une suite reprise plus tard ne melange pas une vieille image).
			bool Temporel(const NkTcCamera &cam, const NkTcSettings &r, const NkBuffers &image, NkBuffers &output) {
				NkTracerHistory &h = Hist();
				const usize n = (usize)cam.L * (usize)cam.H;
				if (r.temporel <= 0.f || image.nb.Size() != n || image.z.Size() != n || image.dir.Size() != n * 3 ||
					image.li2.Size() != n) {
					h.valid = false;
					h.images = 0;
					return false;
				}
				output = image;
				bool blend = false;
				if (h.valid && h.cam.L == cam.L && h.cam.H == cam.H && !SautCamera(h.cam, cam)) {
					static const char *sMut = env::GetEnvVar("NK_TRACEUR_TEMPOREL_MUTATION");
					const bool mutation = sMut && sMut[0] == '1';
					const NkTemporalSummary b = BlendHistory(cam, h.tb, h.cam, Min(r.temporel, 0.98f), mutation, output);
					++h.images;
					NkPrintfOutput("[traceur] TEMPOREL : %.1f %% des pixels avec historique, x%.2f echantillons en "
								   "plus, poids %.2f, "
								   "%d image(s) d'historique%s\n",
								   (double)(100.f * b.shareWith), (double)b.gain, (double)r.temporel, (int)h.images,
								   mutation ? " (MUTATION : sans reprojection)" : "");
					blend = true;
				} else {
					NkPrintfOutput("[traceur] TEMPOREL : historique %s\n",
								   h.valid ? "tombe (coupe, taille)" : "vide (premiere image)");
					h.images = 0;
				}
				h.tb = output;
				h.cam = cam;
				h.valid = true;
				return blend;
			}

			// =====================================================================
			//  (14/12/2026, rendu-film-propre) LE LISSAGE TEMPOREL APRES LE DEBRUITEUR
			// =====================================================================
			// Le film de la maison (10/12) : graine par image, sans historique, 64 a 560 ech. Chaque image debruitee
			// seule par l'OIDN porte SES taches basse frequence (l'aquarelle) et la suivante en porte d'autres : le mur
			// bout (mesure du 14/12, plan P2 fige f00451 x 12 : les taches changent de 0,5 % d'une image a l'autre ; la
			// meme graine partout donne 0). L'historique d'AVANT le debruiteur (Temporel, ci-dessus) supprime les
			// taches mais l'interpolation bilineaire de sommes bruitees, refaite a chaque image, CORRELE le bruit entre
			// pixels voisins : l'OIDN le prend pour un relief et le garde (un grain froisse qui fourmille, mesure du
			// 14/12 : grain au pixel x 2). Ici on moyenne les images DEJA debruitees : le point vu par le pixel
			// (profondeur, camera precedente) reprend la valeur lissee de l'image d'avant, au poids `poids` (moyenne
			// glissante exponentielle) ; les taches de deux images independantes se moyennent, rien n'entre dans
			// l'OIDN. Meme lieu que Temporel (memes tests de plan tangent et d'orientation, meme saut de camera) ; un
			// ecart de luminance au-dela de `tol` (relatif) baisse le poids (une lampe qui change, un reflet qui
			// glisse). NK_TRACEUR_TEMPOREL_APRES=<poids> (0 ou absent : sans, l'image d'avant au bit pres) ;
			// NK_TRACEUR_TEMPOREL_APRES_TOL=<tol> (0,1 par defaut) ; NK_TRACEUR_TEMPOREL_APRES_MUTATION=1 : la
			// contre-epreuve du banc (le meme pixel, sans reprojection : la camera qui bouge laisse une traine).
			// un decimal simple d'une variable (0.8 ou 0,8) ; absent ou vide : `defaut`
			float32 SimpleReal(const char *s, float32 fallback) {
				if (!s || !s[0])
					return fallback;
				float32 v = 0.f, f = 0.f;
				for (; *s; ++s) {
					if (*s >= '0' && *s <= '9') {
						if (f > 0.f) {
							v += (float32)(*s - '0') * f;
							f *= 0.1f;
						} else
							v = v * 10.f + (float32)(*s - '0');
					} else if ((*s == '.' || *s == ',') && f == 0.f)
						f = 0.1f;
				}
				return v;
			}

			NkHistoryAfter &HistAfter() {
				static NkHistoryAfter h;
				return h;
			}

			// la valeur de l'image ancienne (hr, hz, hn ; camera p) au point X (normale nc) vu par le pixel (x, y) de
			// la camera c, en bilineaire sur les quatre voisins qui voient le MEME point (memes tests que BlendHistory)
			// ; faux si moins d'un quart du poids. `mutation` : le meme pixel, sans reprojection (la contre-epreuve).
			bool SamplePrevious(const NkTracerCameraFrame &p, int32 x, int32 y, const NkTracerV3 &X, const NkTracerV3 &nc,
								const NkVector<float32> &hr, const NkVector<float32> &hz, const NkVector<float32> &hn,
								bool mutation, NkTracerV3 &hv) {
				const int32 L = p.L, H = p.H;
				const NkTracerV3 v = X - p.eye;
				const float32 dist = Root(Dot(v, v));
				float32 xq = (float32)x, yq = (float32)y;
				if (!mutation) {
					const float32 zf = Dot(v, p.fw);
					if (zf < 1e-3f)
						return false;
					xq = (Dot(v, p.rt) / (zf * p.th * p.asp) + 1.f) * 0.5f * (float32)L - 0.5f;
					yq = (1.f - Dot(v, p.up) / (zf * p.th)) * 0.5f * (float32)H - 0.5f;
				}
				const int32 x0 = (int32)math::NkFloor(xq), y0 = (int32)math::NkFloor(yq);
				const float32 fx = xq - (float32)x0, fy = yq - (float32)y0;
				float32 acc[3] = {0.f, 0.f, 0.f};
				float32 sw = 0.f;
				for (int32 j = 0; j < 2; ++j)
					for (int32 ii = 0; ii < 2; ++ii) {
						const int32 tx = x0 + ii, ty = y0 + j;
						if (tx < 0 || ty < 0 || tx >= L || ty >= H)
							continue;
						const float32 wb = (ii ? fx : 1.f - fx) * (j ? fy : 1.f - fy);
						if (wb <= 1e-6f)
							continue;
						const usize q = (usize)ty * (usize)L + (usize)tx;
						const float32 zq = hz[q];
						if (!(zq > 0.f) || zq >= kZCiel)
							continue;
						const NkTracerV3 Xq = p.eye + PixelRadius(p, (float32)tx, (float32)ty) * zq;
						if (Abs(Dot(Xq - X, nc)) > 0.01f * dist + 0.01f)
							continue;
						if (Dot(Mk(hn[q * 3], hn[q * 3 + 1], hn[q * 3 + 2]), nc) < 0.9f)
							continue;
						for (int32 k = 0; k < 3; ++k)
							acc[k] += wb * hr[q * 3 + (usize)k];
						sw += wb;
					}
				if (sw < 0.25f)
					return false;
				const float32 inv = 1.f / sw;
				hv = Mk(acc[0] * inv, acc[1] * inv, acc[2] * inv);
				return true;
			}

			// `rgb` (l'image debruitee, lineaire, camera `cam`, profondeur `z`, normales `nrm` de l'image) recoit
			// l'historique ; rend la part des pixels (hors ciel) qui l'ont recu
			float32 SmoothAfter(const NkTcCamera &cam, float32 weights, NkVector<float32> &rgb,
								const NkVector<float32> &z, const NkVector<float32> &nrm, const NkVector<float32> *alb,
								bool logOnce) {
				NkHistoryAfter &h = HistAfter();
				const int32 L = cam.L, H = cam.H;
				const usize n = (usize)L * (usize)H;
				if (weights <= 0.f || rgb.Size() != n * 3 || z.Size() != n || nrm.Size() != n * 3) {
					h.valid = false;
					h.images = 0;
					h.nF = 0;
					return 0.f;
				}
				const float32 tol = SimpleReal(env::GetEnvVar("NK_TRACEUR_TEMPOREL_APRES_TOL"), 0.1f);
				static const char *sMut = env::GetEnvVar("NK_TRACEUR_TEMPOREL_APRES_MUTATION");
				const bool mutation = sMut && sMut[0] == '1';
				const int32 K = (int32)SimpleReal(env::GetEnvVar("NK_TRACEUR_TEMPOREL_APRES_FENETRE"), 0.f);
				const bool window = K >= 2;
				const int32 kMax = K < kWindowMax ? K : kWindowMax;
				// (14/12/2026) LA DEMODULATION PAR L'ALBEDO : NK_TRACEUR_TEMPOREL_APRES_DEMOD=1. Le
				// plan P7 (couloir, camera rapide) : la moyenne reprojetee (bilineaire) floute les TEXTURES (bois D
				// 0,84 -> 0,56, sol 1,03 -> 0,68, erreur +20 %). Or les taches qui bougent sont dans l'ECLAIREMENT, les
				// textures dans l'albedo (l'auxiliaire du debruiteur, net a chaque image). Ici on moyenne l'eclairement
				// seul (image / albedo, plancher 0,02 ; l'historique le garde ainsi), puis on remultiplie par l'albedo
				// de CETTE image : la texture reste celle de l'image, nette. Sans la variable : rien ne change (l'image
				// d'avant au bit pres).
				constexpr float32 kAlbMin = 0.02f;
				static const char *sDem = env::GetEnvVar("NK_TRACEUR_TEMPOREL_APRES_DEMOD");
				const bool demod = sDem && sDem[0] == '1' && alb && alb->Size() == n * 3;
				if (demod)
					for (usize i = 0; i < n * 3; ++i)
						rgb[i] /= Max((*alb)[i], kAlbMin);
				// la coupe : l'image d'avant est trop loin -> tout l'historique tombe
				const bool suffix = h.valid && h.cam.L == L && h.cam.H == H && !SautCamera(h.cam, cam);
				if (!suffix)
					h.nF = 0;
				float32 part = 0.f;
				const NkVector<float32> image = rgb; // l'image debruitee de cette vue (entre dans la fenetre)
				if (suffix && (window ? h.nF > 0 : h.rgb.Size() == n * 3)) {
					const NkTracerCameraFrame c = Frame(cam), p = Frame(h.cam);
					NkTracerCameraFrame pF[kWindowMax];
					for (int32 k = 0; k < h.nF; ++k)
						pF[k] = Frame(h.camF[k]);
					const float32 a0 = Min(weights, 0.98f);
					NkVector<float32> perLine;
					perLine.Resize((usize)H * 2);
					auto line = [&](nk_size yy) {
						const int32 y = (int32)yy;
						float32 seen = 0.f, withIt = 0.f;
						for (int32 x = 0; x < L; ++x) {
							const usize i = (usize)y * (usize)L + (usize)x;
							const float32 zc = z[i];
							if (!(zc > 0.f) || zc >= kZCiel)
								continue;
							seen += 1.f;
							const NkTracerV3 X = c.eye + PixelRadius(c, (float32)x, (float32)y) * zc;
							const NkTracerV3 nc = Mk(nrm[i * 3], nrm[i * 3 + 1], nrm[i * 3 + 2]);
							const NkTracerV3 cv = Mk(image[i * 3], image[i * 3 + 1], image[i * 3 + 2]);
							NkTracerV3 hv{0.f, 0.f, 0.f};
							if (window) {
								// la moyenne de l'image et des anciennes qui voient le meme point, chacune a son poids
								// de tolerance
								NkTracerV3 s = cv;
								float32 sw = 1.f;
								for (int32 k = 0; k < h.nF; ++k) {
									if (!SamplePrevious(pF[k], x, y, X, nc, h.rgbF[k], h.zF[k], h.nrmF[k], mutation,
														hv))
										continue;
									const float32 a = ToleranceWeight(cv, hv, tol);
									s = s + hv * a;
									sw += a;
								}
								if (sw <= 1.f)
									continue;
								const float32 inv = 1.f / sw;
								rgb[i * 3] = s.x * inv;
								rgb[i * 3 + 1] = s.y * inv;
								rgb[i * 3 + 2] = s.z * inv;
							} else {
								if (!SamplePrevious(p, x, y, X, nc, h.rgb, h.z, h.nrm, mutation, hv))
									continue;
								const float32 a = a0 * ToleranceWeight(cv, hv, tol);
								rgb[i * 3] = (1.f - a) * cv.x + a * hv.x;
								rgb[i * 3 + 1] = (1.f - a) * cv.y + a * hv.y;
								rgb[i * 3 + 2] = (1.f - a) * cv.z + a * hv.z;
							}
							withIt += 1.f;
						}
						perLine[(usize)y * 2] = seen;
						perLine[(usize)y * 2 + 1] = withIt;
					};
					threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
					pool.ParallelFor((nk_size)H, line, (nk_size)4);
					pool.Join();
					float64 seen = 0.0, withIt = 0.0;
					for (int32 y = 0; y < H; ++y) {
						seen += perLine[(usize)y * 2];
						withIt += perLine[(usize)y * 2 + 1];
					}
					part = seen > 0.0 ? (float32)(withIt / seen) : 0.f;
					++h.images;
					if (logOnce) {
						if (window)
							NkPrintfOutput("[traceur] TEMPOREL APRES : %.1f %% des pixels avec historique, fenetre de "
										   "%d image(s) sur %d, tol %.2f%s\n",
										   (double)(100.f * part), (int)(h.nF + 1), (int)kMax, (double)tol,
										   mutation ? " (MUTATION : sans reprojection)" : "");
						else
							NkPrintfOutput("[traceur] TEMPOREL APRES : %.1f %% des pixels avec historique, poids %.2f, "
										   "tol %.2f, %d image(s)%s\n",
										   (double)(100.f * part), (double)a0, (double)tol, (int)h.images,
										   mutation ? " (MUTATION : sans reprojection)" : "");
					}
				} else {
					if (logOnce)
						NkPrintfOutput("[traceur] TEMPOREL APRES : historique %s\n",
									   h.valid ? "tombe (coupe, taille)" : "vide (premiere image)");
					h.images = 0;
				}
				// la moyenne glissante garde sa SORTIE ; la fenetre garde l'IMAGE debruitee (la plus recente en tete)
				h.rgb = rgb;
				h.z = z;
				h.nrm = nrm;
				h.cam = cam;
				h.valid = true;
				if (window) {
					const int32 guard = kMax - 1; // les K - 1 anciennes + l'image = K
					int32 m = h.nF < guard ? h.nF + 1 : guard;
					for (int32 k = m - 1; k > 0; --k) {
						h.camF[k] = h.camF[k - 1];
						h.rgbF[k] = h.rgbF[k - 1];
						h.zF[k] = h.zF[k - 1];
						h.nrmF[k] = h.nrmF[k - 1];
					}
					if (m > 0) {
						h.camF[0] = cam;
						h.rgbF[0] = image;
						h.zF[0] = z;
						h.nrmF[0] = nrm;
					}
					h.nF = m;
				}
				// (14/12) la demodulation : l'historique a garde l'eclairement ; l'image recoit l'albedo
				if (demod)
					for (usize i = 0; i < n * 3; ++i)
						rgb[i] *= Max((*alb)[i], kAlbMin);
				return part;
			}

			uint64 BvhFingerprint(const NkTracerScene &g, usize nt) {
				uint64 h = 1469598103934665603ull ^ ((uint64)kBvhVersion << 32) ^ (uint64)nt;
				for (usize i = 0; i < nt; ++i) {
					const NkTriangle &t = g.tris[i];
					const float32 f[9] = {t.v0.x, t.v0.y, t.v0.z, t.e1.x, t.e1.y, t.e1.z, t.e2.x, t.e2.y, t.e2.z};
					for (int32 k = 0; k < 9; ++k) {
						uint32 w;
						memory::NkMemCopy(&w, &f[k], sizeof(w));
						h = (h ^ (uint64)w) * 1099511628211ull;
					}
				}
				return h;
			}
		} // namespace pt_interne

	} // namespace renderer
} // namespace nkentseu
