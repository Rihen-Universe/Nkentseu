/**
 * @file NkPathTracerIntegrator.cpp
 * @brief Traceur de chemins : l'intégrateur (lumière le long d'un chemin).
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

			NkTracerV3 FlakeNormal(NkTracerV3 p, NkTracerV3 n, float32 amount, float32 size) {
				const float32 inv = 1.f / size;
				const int32 ix = (int32)math::NkFloor(p.x * inv), iy = (int32)math::NkFloor(p.y * inv),
							iz = (int32)math::NkFloor(p.z * inv);
				uint32 e = ((uint32)ix * 73856093u) ^ ((uint32)iy * 19349663u) ^ ((uint32)iz * 83492791u);
				const float32 k = kPaillettesIncl * amount;
				const float32 rx = (float32)(PcgPaillette(e) >> 8u) * (1.f / 16777216.f) * 2.f - 1.f;
				const float32 ry = (float32)(PcgPaillette(e) >> 8u) * (1.f / 16777216.f) * 2.f - 1.f;
				const float32 rz = (float32)(PcgPaillette(e) >> 8u) * (1.f / 16777216.f) * 2.f - 1.f;
				const NkTracerV3 t = Norm(n + Mk(rx, ry, rz) * k);
				// une paillette ne se retourne pas : trop couchee, elle reprend la normale lisse
				return Dot(t, n) > 0.1f ? t : n;
			}

			void Surf(const NkTracerScene &g, const NkImpact &h, NkTracerV3 o, NkTracerV3 d, bool withoutMaps, bool withoutClearcoat, bool argile,
					  NkTracerSurface &S) {
				const NkTriangle &t = g.tris.Data()[h.sorting];
				const float32 w0 = 1.f - h.b1 - h.b2;
				S.p = o + d * h.t;
				const float32 *N = g.s.N.Data();
				NkTracerV3 ns = Mk(N[t.i0 * 3] * w0 + N[t.i1 * 3] * h.b1 + N[t.i2 * 3] * h.b2,
						   N[t.i0 * 3 + 1] * w0 + N[t.i1 * 3 + 1] * h.b1 + N[t.i2 * 3 + 1] * h.b2,
						   N[t.i0 * 3 + 2] * w0 + N[t.i1 * 3 + 2] * h.b1 + N[t.i2 * 3 + 2] * h.b2);
				ns = Norm(ns);
				NkTracerV3 ng = Norm(Cross(t.e1, t.e2));
				if (Dot(ng, ns) < 0.f)
					ng = ng * -1.f;
				const NkScMateriau &m = g.s.mats.Data()[t.mat];
				S.mat = t.mat;
				S.verre = m.transmission > 0.5f;
				S.index = m.index;												  // (02/12/2026)
				S.absorption = Mk(m.absorption[0], m.absorption[1], m.absorption[2]); // (03/12/2026)
				S.absorbe = S.verre && (m.absorption[0] > 0.f || m.absorption[1] > 0.f || m.absorption[2] > 0.f);
				S.rug = Max(m.rugosite, 0.03f);
				S.metal = m.metal;
				S.albedo = Mk(m.color[0], m.color[1], m.color[2]);
				S.emis = S.albedo * m.emission;
				S.lustre = m.lustre;
				S.lustreRug = m.lustreRug;
				if (!withoutMaps && m.className >= 0 && m.className < NK_MaterialClass_Count && g.maps[m.className].w > 0) {
					const NkTracerMap &c = g.maps[m.className];
					const float32 *UV = g.s.UV.Data();
					const float32 u = (UV[t.i0 * 2] * w0 + UV[t.i1 * 2] * h.b1 + UV[t.i2 * 2] * h.b2) / m.tile;
					const float32 v =
						(UV[t.i0 * 2 + 1] * w0 + UV[t.i1 * 2 + 1] * h.b1 + UV[t.i2 * 2 + 1] * h.b2) / m.tile;
					float32 fu = u - (float32)(int32)u, fv = v - (float32)(int32)v;
					if (fu < 0.f)
						fu += 1.f;
					if (fv < 0.f)
						fv += 1.f;
					int32 x = (int32)(fu * (float32)c.w), y = (int32)((1.f - fv) * (float32)c.h);
					x = x < 0 ? 0 : (x >= c.w ? c.w - 1 : x);
					y = y < 0 ? 0 : (y >= c.h ? c.h - 1 : y);
					const uint8 *px = c.rgb.Data() + ((usize)y * (usize)c.w + (usize)x) * 3;
					if (NkMatiereDe(m.className).ownColor) {
						// carte a COULEUR PROPRE (herbe) : ses teintes, a la luminance de la matiere. La
						// diviser canal par canal virait la terre au mauve (lu sur `tc1`).
						const float32 k = Luminance(S.albedo) / Max(0.02f, Luminance(Mk(c.moy[0], c.moy[1], c.moy[2])));
						S.albedo = Mk(Min(0.98f, g.lin[px[0]] * k), Min(0.98f, g.lin[px[1]] * k),
									  Min(0.98f, g.lin[px[2]] * k));
					} else
						S.albedo = Mk(Min(0.98f, S.albedo.x * g.lin[px[0]] / c.moy[0]),
									  Min(0.98f, S.albedo.y * g.lin[px[1]] / c.moy[1]),
									  Min(0.98f, S.albedo.z * g.lin[px[2]] / c.moy[2]));
				}
				// (11/11/2026) LA CARTE DE L'OBJET : texel x couleur, comme le temps reel (texture x teinte)
				if (!withoutMaps)
					if (const uint8 *px = ObjectTexel(g, t, h.b1, h.b2)) {
						S.albedo = Mk(Min(0.98f, S.albedo.x * g.lin[px[0]]), Min(0.98f, S.albedo.y * g.lin[px[1]]),
									  Min(0.98f, S.albedo.z * g.lin[px[2]]));
						// (13/11) une PHOTO : l'alpha est la rugosite (orm.g), x celle de la matiere (le temps reel :
						// rog = orm.g x roughness)
						if (g.cobj.Data()[g.mapOf.Data()[t.mat]].rugA)
							S.rug = Max(m.rugosite * (float32)px[3] / 255.f, 0.03f);
					}
				// (13/11) LA NORMALE D'UNE PHOTO : le repere T = derivee des UV du triangle, B = cross(N, T) comme le
				// temps reel (pbr.vert ; B suit les v croissants, le bas de l'image) ; la carte cuite a son vert sur B
				// (NkMatieresPhoto : verifie contre le deplacement). Avant le retournement des deux faces : il
				// l'emporte.
				if (!withoutMaps && (usize)t.mat < g.normalOf.Size() && g.normalOf.Data()[t.mat] >= 0)
					if (const uint8 *pn = MapTexel(g, g.normalOf.Data()[t.mat], t, h.b1, h.b2)) {
						const float32 *UV = g.s.UV.Data();
						const float32 du1 = UV[t.i1 * 2] - UV[t.i0 * 2], du2 = UV[t.i2 * 2] - UV[t.i0 * 2];
						const float32 dv1 = UV[t.i1 * 2 + 1] - UV[t.i0 * 2 + 1],
									  dv2 = UV[t.i2 * 2 + 1] - UV[t.i0 * 2 + 1];
						const float32 det = du1 * dv2 - du2 * dv1;
						if (Abs(det) > 1e-12f) {
							NkTracerV3 T = (t.e1 * dv2 - t.e2 * dv1) * (1.f / det);
							T = T - ns * Dot(ns, T);
							if (Dot(T, T) > 1e-12f) {
								T = Norm(T);
								const NkTracerV3 B = Cross(ns, T);
								const float32 nx = (float32)pn[0] / 127.5f - 1.f, ny = (float32)pn[1] / 127.5f - 1.f,
											  nz = (float32)pn[2] / 127.5f - 1.f;
								ns = Norm(T * nx + B * ny + ns * nz);
							}
						}
					}
				S.trans = S.verre ? 0.f : Max(0.f, Min(1.f, m.translucide));
				// deux faces pour l'opaque : la normale regarde le rayon
				if (!S.verre && Dot(ng, d) > 0.f) {
					ng = ng * -1.f;
					ns = ns * -1.f;
				}
				if (!S.verre && Dot(ns, d) > 0.f)
					ns = ns - ng * (Dot(ns, ng) * 2.f); // normale de rendu tournee vers le rayon
				S.ng = ng;
				S.ns = Norm(ns);
				S.nb = S.ns;
				S.vernis = 0.f;
				S.vernisRug = 0.03f;
				if (!withoutClearcoat && !S.verre) {
					S.vernis = m.vernis;
					S.vernisRug = Max(m.vernisRug, 0.03f);
					if (m.paillettes > 0.f)
						S.nb = FlakeNormal(S.p, S.ns, m.paillettes, NkCpFlakeSize(m.flakeDensity));
				}
				// (10/11) L'ARGILE : la matiere opaque devient le blanc mat ; le verre reste, l'emission (calculee
				// plus haut de la couleur de la matiere) reste
				if (argile && !S.verre) {
					S.albedo = Mk(kArgileAlbedo, kArgileAlbedo, kArgileAlbedo);
					S.rug = kArgileRug;
					S.metal = 0.f;
					S.lustre = 0.f;
					S.vernis = 0.f;
					S.nb = S.ns;
					S.trans = 0.f;
				}
			}

			// BSDF opaque de la BASE : valeur f x cos(wi), autour de la normale `n` (S.ns, ou la normale
			// de la paillette S.nb). Avec n = S.ns : le calcul d'avant, au bit pres.
			NkTracerV3 EvalBase(const NkTracerScene &g, const NkTracerSurface &S, NkTracerV3 n, NkTracerV3 wo, NkTracerV3 wi) {
				const float32 nl = Dot(n, wi), nv = Dot(n, wo);
				if (nl <= 0.f || nv <= 0.f || Dot(S.ng, wi) <= 0.f)
					return NkTracerV3{0.f, 0.f, 0.f};
				const NkTracerV3 f0 = Schlick(NkTracerV3{0.04f, 0.04f, 0.04f}, 1.f) * (1.f - S.metal) + S.albedo * S.metal;
				const NkTracerV3 h = Norm(wo + wi);
				const float32 a2 = (S.rug * S.rug) * (S.rug * S.rug);
				const NkTracerV3 F = Schlick(f0, Max(0.f, Dot(wo, h)));
				const float32 spec = DGgx(Max(0.f, Dot(n, h)), a2) * G1(nl, a2) * G1(nv, a2) / (4.f * nl * nv + 1e-8f);
				const float32 invPi = g.benchMutation ? 1.f : 1.f / kPi;
				const NkTracerV3 kd = Mul(S.albedo, NkTracerV3{1.f, 1.f, 1.f} - F) * ((1.f - S.metal) * invPi);
				NkTracerV3 lustre{0.f, 0.f, 0.f};
				if (S.lustre > 0.f) {
					// (10/11/2026) LE LUSTRE DES FIBRES (sheen) : distribution « Charlie » (Estevez et Kulla
					// 2017) et visibilite de Neubelt -- la meme que pbr.frag.nksl. Teinte : la couleur
					// eclaircie de moitie (le reflet des fibres est plus clair que leur fond).
					const float32 nh = Max(0.f, Dot(n, h));
					const float32 al = Max(S.lustreRug, 0.07f), inv = 1.f / al;
					const float32 sin2 = Max(0.f, 1.f - nh * nh);
					const float32 D =
						(2.f + inv) * (float32)math::NkPow((float64)sin2, (float64)(0.5f * inv)) / (2.f * kPi);
					const float32 Vn = 1.f / (4.f * (nl + nv - nl * nv) + 1e-6f);
					lustre = (S.albedo * 0.5f + NkTracerV3{0.5f, 0.5f, 0.5f}) * (S.lustre * D * Vn);
				}
				// return (kd + F * spec + lustre) * nl; (28/12/2026) avant la conservation de l'energie ; garde sous
				// NK_ENERGIE_AVANT=1
				if (EnergyBefore())
					return (kd + F * spec + lustre) * nl;
				const float32 muO = Min(nv, 1.f), muI = Min(nl, 1.f);
				const float32 eO = EnergyE(muO, S.rug), eI = EnergyE(muI, S.rug),
							  eAvg = EnergyAvg(kNkEnergyEavg, S.rug);
				// (c) la diffusion multiple : la reflectance moyenne de Schlick, F0 + (1 - F0) / 21
				const NkTracerV3 fAvg = f0 + (NkTracerV3{1.f, 1.f, 1.f} - f0) * (1.f / 21.f);
				const float32 lobe = (1.f - eO) * (1.f - eI) / (kPi * Max(1e-4f, 1.f - eAvg));
				const NkTracerV3 ms = NkTracerV3{EnergyFms(fAvg.x, eAvg), EnergyFms(fAvg.y, eAvg), EnergyFms(fAvg.z, eAvg)} * lobe;
				// (b) le diffus couple
				const float32 dO = EnergyDielectric(muO, S.rug), dI = EnergyDielectric(muI, S.rug);
				const float32 couple = (1.f - dO) * (1.f - dI) / Max(1e-4f, 1.f - EnergyDielectricAvg(S.rug));
				const NkTracerV3 kdCouple = S.albedo * ((1.f - S.metal) * invPi * couple);
				// (a) le lustre retire a la base ce qu'il renvoie
				float32 under = 1.f;
				if (S.lustre > 0.f) {
					const float32 al = Max(S.lustreRug, 0.07f);
					const float32 tint = Max(S.albedo.x, Max(S.albedo.y, S.albedo.z)) * 0.5f + 0.5f;
					const float32 s = Min(1.f, S.lustre * tint);
					under = Max(0.f, Min(1.f - s * EnergyL(muO, al), 1.f - s * EnergyL(muI, al)));
				}
				return ((kdCouple + F * spec + ms) * under + lustre) * nl;
			}

			// BSDF opaque : valeur f x cos(wi) -- la base (normale de paillette), puis le vernis (normale lisse)
			NkTracerV3 EvalBsdf(const NkTracerScene &g, const NkTracerSurface &S, NkTracerV3 wo, NkTracerV3 wi) {
				// (11/11/2026) LA FEUILLE MINCE : de l'autre cote, un Lambert x translucide (la lumiere qui
				// traverse la feuille) ; de ce cote-ci, la surface comme avant. Sans translucide : rien ne change.
				if (S.trans > 0.f && Dot(S.ng, wi) < 0.f)
					return S.albedo * (S.trans * Max(0.f, -Dot(S.ns, wi)) / kPi);
				if (S.vernis <= 0.f)
					return EvalBase(g, S, S.nb, wo, wi);
				const float32 nl = Dot(S.ns, wi), nv = Dot(S.ns, wo);
				if (nl <= 0.f || nv <= 0.f || Dot(S.ng, wi) <= 0.f)
					return NkTracerV3{0.f, 0.f, 0.f};
				const NkTracerV3 base = EvalBase(g, S, S.nb, wo, wi);
				const NkTracerV3 h = Norm(wo + wi);
				const float32 a2 = (S.vernisRug * S.vernisRug) * (S.vernisRug * S.vernisRug);
				const float32 kh = 1.f - Max(0.f, Dot(wo, h));
				const float32 Fc = 0.04f + 0.96f * kh * kh * kh * kh * kh;
				const float32 sc = DGgx(Max(0.f, Dot(S.ns, h)), a2) * G1(nl, a2) * G1(nv, a2) / (4.f * nl * nv + 1e-8f);
				const float32 att = g.mutationVernis ? 1.f : 1.f - S.vernis * AlbedoVernis(nv);
				const float32 c = S.vernis * Fc * sc * nl;
				return base * att + NkTracerV3{c, c, c};
			}

			float32 ProbaSpec(const NkTracerSurface &S) {
				// return S.metal > 0.5f ? 1.f : (S.rug < 0.3f ? 0.4f : 0.15f); (28/12/2026) avant : un metal ne tirait
				// que dans son lobe GGX ; le lobe de compensation (large, en cosinus) recoit la moitie de ce que le GGX
				// perd
				if (EnergyBefore())
					return S.metal > 0.5f ? 1.f : (S.rug < 0.3f ? 0.4f : 0.15f);
				return S.metal > 0.5f ? 1.f - 0.5f * (1.f - EnergyAvg(kNkEnergyEavg, S.rug))
									  : (S.rug < 0.3f ? 0.4f : 0.15f);
			}

			float32 PdfBase(const NkTracerSurface &S, NkTracerV3 n, NkTracerV3 wo, NkTracerV3 wi) {
				const float32 nl = Dot(n, wi);
				if (nl <= 0.f)
					return 0.f;
				const NkTracerV3 h = Norm(wo + wi);
				const float32 a2 = (S.rug * S.rug) * (S.rug * S.rug);
				const float32 nh = Max(0.f, Dot(n, h));
				const float32 ps = ProbaSpec(S);
				const float32 pSpec = DGgx(nh, a2) * nh / (4.f * Max(1e-6f, Dot(wo, h)));
				return ps * pSpec + (1.f - ps) * nl / kPi;
			}

			float32 PdfBsdf(const NkTracerSurface &S, NkTracerV3 wo, NkTracerV3 wi) {
				if (S.trans <= 0.f)
					return ReflectionPdf(S, wo, wi);
				const float32 pT = ProbaTransmis(S);
				if (Dot(S.ng, wi) < 0.f)
					return pT * Max(0.f, -Dot(S.ns, wi)) / kPi;
				return (1.f - pT) * ReflectionPdf(S, wo, wi);
			}

			float32 ReflectionPdf(const NkTracerSurface &S, NkTracerV3 wo, NkTracerV3 wi) {
				const float32 pb = PdfBase(S, S.nb, wo, wi);
				if (S.vernis <= 0.f)
					return pb;
				float32 pc = 0.f;
				if (Dot(S.ns, wi) > 0.f) {
					const NkTracerV3 h = Norm(wo + wi);
					const float32 a2 = (S.vernisRug * S.vernisRug) * (S.vernisRug * S.vernisRug);
					const float32 nh = Max(0.f, Dot(S.ns, h));
					pc = DGgx(nh, a2) * nh / (4.f * Max(1e-6f, Dot(wo, h)));
				}
				const float32 pv = ProbaVernis(S);
				return (1.f - pv) * pb + pv * pc;
			}

			// un tirage GGX autour de n, de rugosite rug (u1, u2 donnes)
			NkTracerV3 SampleGgx(NkTracerV3 n, float32 rug, NkTracerV3 wo, float32 u1, float32 u2) {
				NkTracerV3 t, b;
				Base(n, t, b);
				const float32 a2 = (rug * rug) * (rug * rug);
				const float32 ct = Root((1.f - u1) / (1.f + (a2 - 1.f) * u1));
				const float32 st = Root(1.f - ct * ct);
				const float32 ph = 2.f * kPi * u2;
				const NkTracerV3 h = t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + n * ct;
				return h * (2.f * Dot(wo, h)) - wo;
			}

			NkTracerV3 SampleBase(const NkTracerSurface &S, NkTracerV3 n, NkTracerV3 wo, NkRng &r) {
				NkTracerV3 t, b;
				Base(n, t, b);
				const float32 u1 = r.F(), u2 = r.F();
				if (r.F() < ProbaSpec(S)) {
					const float32 a2 = (S.rug * S.rug) * (S.rug * S.rug);
					const float32 ct = Root((1.f - u1) / (1.f + (a2 - 1.f) * u1));
					const float32 st = Root(1.f - ct * ct);
					const float32 ph = 2.f * kPi * u2;
					const NkTracerV3 h = t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + n * ct;
					return h * (2.f * Dot(wo, h)) - wo;
				}
				const float32 rr = Root(u1), ph = 2.f * kPi * u2;
				return Norm(t * (rr * math::NkCos(ph)) + b * (rr * math::NkSin(ph)) + n * Root(1.f - u1));
			}

			NkTracerV3 SampleBsdf(const NkTracerSurface &S, NkTracerV3 wo, NkRng &r) {
				// (11/11) la feuille mince : un Lambert de l'autre cote ; sans translucide, AUCUN tirage de
				// plus (les rendus d'avant restent identiques au pixel)
				if (S.trans > 0.f && r.F() < ProbaTransmis(S)) {
					const NkTracerV3 nd = S.ns * -1.f;
					NkTracerV3 t, b;
					Base(nd, t, b);
					const float32 u1 = r.F(), u2 = r.F();
					const float32 rr = Root(u1), ph = 2.f * kPi * u2;
					return Norm(t * (rr * math::NkCos(ph)) + b * (rr * math::NkSin(ph)) + nd * Root(1.f - u1));
				}
				// sans vernis : aucun tirage de plus (les rendus d'avant restent identiques)
				if (S.vernis > 0.f && r.F() < ProbaVernis(S)) {
					const float32 u1 = r.F(), u2 = r.F();
					return SampleGgx(S.ns, S.vernisRug, wo, u1, u2);
				}
				return SampleBase(S, S.nb, wo, r);
			}

			NkTracerV3 Ciel(const NkTracerScene &g, NkTracerV3 d) {
				const NkScArchviz &s = g.s;
				// (10/11/2026) LE CIEL EN TABLE (le ciel physique du temps reel, NkHosekCielTable) :
				// bilineaire en (phi, theta), periodique en phi
				if (s.cielW > 0 && s.cielH > 0 && s.cielTable.Size() >= (usize)s.cielW * (usize)s.cielH * 3u) {
					const float32 yy = d.y < -1.f ? -1.f : (d.y > 1.f ? 1.f : d.y);
					const float32 th = math::NkAcos(yy);
					float32 ph = math::NkAtan2(d.z, d.x);
					if (ph < 0.f)
						ph += 2.f * kPi;
					const float32 fx = ph / (2.f * kPi) * (float32)s.cielW - 0.5f;
					const float32 fy = th / kPi * (float32)s.cielH - 0.5f;
					int32 x0 = (int32)math::NkFloor(fx), y0 = (int32)math::NkFloor(fy);
					const float32 tx = fx - (float32)x0, ty = fy - (float32)y0;
					auto texel = [&](int32 x, int32 y) {
						x = ((x % s.cielW) + s.cielW) % s.cielW;
						y = y < 0 ? 0 : (y >= s.cielH ? s.cielH - 1 : y);
						const float32 *p = s.cielTable.Data() + ((usize)y * (usize)s.cielW + (usize)x) * 3u;
						return Mk(p[0], p[1], p[2]);
					};
					const NkTracerV3 a = texel(x0, y0) * (1.f - tx) + texel(x0 + 1, y0) * tx;
					const NkTracerV3 b = texel(x0, y0 + 1) * (1.f - tx) + texel(x0 + 1, y0 + 1) * tx;
					return (a * (1.f - ty) + b * ty) * s.cielIntensite;
				}
				// sous l'horizon : la teinte d'horizon (le terrain cache ces directions dans la
				// maison). Une premiere version y mettait la MOITIE : le four blanc l'a vu (0,589
				// au lieu de 0,8 ; le verre 0,73 au lieu de 1).
				// (13/11/2026) le degrade a une seule ecriture, partagee avec la cuisson du ciel a nuages
				// (NkScCielDegrade) ; le calcul d'avant :
				//   hz, ze ; if (d.y < 0.f) return hz * s.cielIntensite ;
				//   const float32 k = Racine(d.y) ; return (hz * (1.f - k) + ze * k) * s.cielIntensite ;
				float32 c[3];
				NkScCielDegrade(s, d.x, d.y, d.z, c);
				return Mk(c[0], c[1], c[2]) * s.cielIntensite;
			}

			// NEE : soleil + une source (RIS) ; renvoie la contribution (sans le debit)
			NkTracerV3 Directe(const NkTracerScene &g, NkCtx &c, const NkTracerSurface &S, NkTracerV3 wo, NkRng &r) {
				NkTracerV3 L{0.f, 0.f, 0.f};
				const NkTracerV3 o = S.p + S.ng * 2e-3f;
				// (11/11) la feuille mince recoit aussi la lumiere par son autre face : le rayon d'ombre part de ce
				// cote-la
				const NkTracerV3 oDos = S.p - S.ng * 2e-3f;
				const bool mince = S.trans > 0.f;
				if (!c.r->withoutSun && !gBenchDiskOnly && Luminance(c.soleilE) > 0.f &&
					(Dot(S.ng, c.soleil) > 0.f || mince)) {
					NkTracerV3 t, b;
					Base(c.soleil, t, b);
					const float32 ct = 1.f - r.F() * (1.f - c.cosSoleil), st = Root(1.f - ct * ct),
								  ph = 2.f * kPi * r.F();
					const NkTracerV3 wi = Norm(t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + c.soleil * ct);
					const NkTracerV3 f = EvalBsdf(g, S, wo, wi);
					if (Luminance(f) > 0.f) {
						++c.rays;
						// (03/12/2026) &c.absPath : le rayon d'ombre part du milieu du chemin (l'eau)
						const NkTracerV3 tr = Transmission(g, (mince && Dot(S.ng, wi) < 0.f) ? oDos : o, wi, 1e6f, &c.absPath);
						L = L + Mul(Mul(f, c.soleilE), tr);
					}
				}
				const usize ns = g.s.sources.Size();
				const NkScSource *SRC = g.s.sources.Data();
				const float32 *CDF = g.cdfSources.Data();
				if (!c.r->withoutSources && ns > 0 && g.totalPower > 0.f) {
					// RIS : `risCandidats` candidates (8 par defaut ; (13/11) la nuit, des centaines de lampes : la
					// plupart des tirages tombaient dans d'autres pieces) tirees selon la puissance
					const int32 M = c.r->risCandidats < 1 ? 1 : (c.r->risCandidats > 32 ? 32 : c.r->risCandidats);
					int32 cand[32];
					float32 w[32], sum = 0.f;
					// (04/12/2026) LA GRILLE DES LAMPES (LightGrid) : une candidate sur grAlpha est tiree
					// dans la liste de la case du point, les autres selon la puissance ; le poids RIS prend la
					// probabilite du MELANGE (sans biais : la puissance couvre toutes les lampes). Sans grille, al = 0
					// : u = r.F() x puissance, le tirage d'avant au bit pres.
					const int32 gcase = GridCell(g, S.p);
					const float32 al = (gcase >= 0 && g.grIdx[(usize)gcase * (usize)kGrK] >= 0) ? g.grAlpha : 0.f;
					for (int32 k = 0; k < M; ++k) {
						const float32 u0 = r.F();
						usize lo = 0, hi = ns - 1;
						if (u0 < al) {
							const float32 uc = u0 / al;
							const int32 *gi = g.grIdx.Data() + (usize)gcase * (usize)kGrK;
							const float32 *gcd = g.grCdf.Data() + (usize)gcase * (usize)kGrK;
							int32 j = 0;
							while (j < kGrK - 1 && gi[j + 1] >= 0 && gcd[j] < uc)
								++j;
							lo = (usize)gi[j];
						} else {
							const float32 u = (al > 0.f ? (u0 - al) / (1.f - al) : u0) * g.totalPower;
							while (lo < hi) {
								const usize mi = (lo + hi) / 2;
								if (CDF[mi] < u)
									lo = mi + 1;
								else
									hi = mi;
							}
						}
						cand[k] = (int32)lo;
						const NkScSource &q = SRC[lo];
						const NkTracerV3 dv = Mk(q.p[0], q.p[1], q.p[2]) - S.p;
						const float32 d2 = Max(Dot(dv, dv), q.radius * q.radius + 1e-4f);
						const NkTracerV3 wi = dv * (1.f / Root(d2));
						float32 ph = q.intensite * (mince ? Abs(Dot(S.ns, wi)) : Max(0.f, Dot(S.ns, wi))) / d2;
						if (q.type == 1) {
							const float32 ca = -Dot(wi, Mk(q.dir[0], q.dir[1], q.dir[2]));
							ph *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
						}
						float32 p = q.puissance / g.totalPower;
						if (al > 0.f &&
							!g.gridMutation) // (04/12/2026) la probabilite du melange ; MUTATION : la puissance seule
							p = (1.f - al) * p + al * QCase(g, gcase, (int32)lo);
						w[k] = p > 0.f ? ph / p : 0.f;
						sum += w[k];
					}
					if (sum > 0.f) {
						float32 u = r.F() * sum;
						int32 k = 0;
						while (k < M - 1 && u >= w[k]) {
							u -= w[k];
							++k;
						}
						const NkScSource &q = SRC[cand[k]];
						// un point de la sphere de la source (ombres douces)
						const float32 z = 1.f - 2.f * r.F(), ph2 = 2.f * kPi * r.F(), rz = Root(1.f - z * z);
						const NkTracerV3 pl =
							Mk(q.p[0], q.p[1], q.p[2]) + Mk(rz * math::NkCos(ph2), z, rz * math::NkSin(ph2)) * q.radius;
						const NkTracerV3 dv = pl - S.p;
						const float32 d2 = Max(Dot(dv, dv), 1e-4f);
						const float32 dl = Root(d2);
						const NkTracerV3 wi = dv * (1.f / dl);
						float32 I = q.intensite;
						if (q.type == 1) {
							const float32 ca = -Dot(wi, Mk(q.dir[0], q.dir[1], q.dir[2]));
							I *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
						}
						const NkTracerV3 f = EvalBsdf(g, S, wo, wi);
						if (I > 0.f && Luminance(f) > 0.f) {
							++c.rays;
							const NkTracerV3 tr =
								Transmission(g, (mince && Dot(S.ng, wi) < 0.f) ? oDos : o, wi, dl - 2e-3f, &c.absPath);
							// estimateur RIS : f L / p_chap x (somme / M)
							const NkTracerV3 cen = Mk(q.p[0], q.p[1], q.p[2]) - S.p;
							const float32 dc2 = Max(Dot(cen, cen), q.radius * q.radius + 1e-4f);
							const float32 cn = Dot(S.ns, cen * (1.f / Root(dc2)));
							float32 phy = q.intensite * (mince ? Abs(cn) : Max(0.f, cn)) / dc2;
							if (q.type == 1) {
								const float32 ca = -Dot(cen * (1.f / Root(dc2)), Mk(q.dir[0], q.dir[1], q.dir[2]));
								phy *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
							}
							if (phy > 0.f) {
								const float32 W = (sum / (float32)M) / phy;
								const NkTracerV3 Li = Mk(q.color[0], q.color[1], q.color[2]) * (I / d2);
								L = L + Mul(Mul(f, Li), tr) * W;
							}
						}
					}
				}
				return L;
			}

			// UN chemin ; aov : albedo et normale du premier impact diffus, profondeur
			// (13/11) la LUMIERE DIRECTE en un point du milieu : le soleil (phase x eclairement x transmission, la
			// boite comprise) et une source tiree selon la puissance (intensite / d^2 x phase x transmission /
			// probabilite)
			NkTracerV3 MiddleDirect(const NkTracerScene &g, NkCtx &c, NkTracerV3 p, NkTracerV3 d, NkRng &r) {
				NkTracerV3 L{0.f, 0.f, 0.f};
				if (!c.r->withoutSun && Luminance(c.soleilE) > 0.f) {
					++c.rays;
					const NkTracerV3 tr = Transmission(g, p, c.soleil, 1e6f, &c.absPath); // (03/12/2026)
					L = L + Mul(c.soleilE, tr) * PhaseHG(Dot(d, c.soleil), GMiddle());
				}
				const usize ns = g.s.sources.Size();
				if (!c.r->withoutSources && ns > 0 && g.totalPower > 0.f) {
					const float32 u = r.F() * g.totalPower;
					const float32 *CDF = g.cdfSources.Data();
					usize lo = 0, hi = ns - 1;
					while (lo < hi) {
						const usize mi = (lo + hi) / 2;
						if (CDF[mi] < u)
							lo = mi + 1;
						else
							hi = mi;
					}
					const NkScSource &q = g.s.sources.Data()[lo];
					const float32 pr = q.puissance / g.totalPower;
					const NkTracerV3 dv = Mk(q.p[0], q.p[1], q.p[2]) - p;
					const float32 d2 = Max(Dot(dv, dv), q.radius * q.radius + 1e-4f);
					const float32 dl = Root(d2);
					const NkTracerV3 wi = dv * (1.f / dl);
					float32 I = q.intensite;
					if (q.type == 1) {
						const float32 ca = -Dot(wi, Mk(q.dir[0], q.dir[1], q.dir[2]));
						I *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
					}
					if (I > 0.f && pr > 0.f) {
						++c.rays;
						const NkTracerV3 tr = Transmission(g, p, wi, dl - 2e-3f, &c.absPath); // (03/12/2026)
						L = L + Mul(Mk(q.color[0], q.color[1], q.color[2]), tr) *
									(I / d2 * PhaseHG(Dot(d, wi), GMiddle()) / pr);
					}
				}
				return L;
			}

			// une direction tiree selon la phase de Henyey-Greenstein autour de la propagation `d`
			NkTracerV3 SampleHG(NkTracerV3 d, float32 gg, NkRng &r) {
				const float32 u1 = r.F(), u2 = r.F();
				float32 ct;
				if (Abs(gg) < 1e-3f)
					ct = 1.f - 2.f * u1;
				else {
					const float32 s = (1.f - gg * gg) / (1.f - gg + 2.f * gg * u1);
					ct = (1.f + gg * gg - s * s) / (2.f * gg);
				}
				ct = Max(-1.f, Min(1.f, ct));
				const float32 st = Root(Max(0.f, 1.f - ct * ct)), ph = 2.f * kPi * u2;
				const NkTracerV3 a = Abs(d.x) > 0.9f ? Mk(0.f, 1.f, 0.f) : Mk(1.f, 0.f, 0.f);
				const NkTracerV3 t = Norm(Cross(a, d));
				const NkTracerV3 b = Cross(d, t);
				return Norm(t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + d * ct);
			}

			// (13/11) `aDir` : la part DIRECTE du chemin (tout ce qui est compte jusqu'a la lumiere directe du premier
			// impact non speculaire compris : emission vue, ciel vu par une vitre, soleil et sources sur ce point) ; le
			// reste est l'INDIRECT -- le debruiteur les filtre a part (Debruiter2). Le meme partage que le nuanceur.
			NkTracerV3 Path(const NkTracerScene &g, NkCtx &c, NkTracerV3 o, NkTracerV3 d, NkRng &r, NkTracerV3 &aAlb, NkTracerV3 &aNrm, float32 &aZ, NkTracerV3 *aDir) {
				NkTracerV3 L{0.f, 0.f, 0.f}, beta{1.f, 1.f, 1.f};
				bool speculaire = !c.probe, aov = false, dirTaken = false;
				const int32 maxRebonds = c.r->unRebond ? 1 : c.r->rebonds;
				// (03/12/2026) LE MILIEU ABSORBANT du chemin : l'air au depart (la camera, une sonde) ; un
				// dielectrique absorbant traverse en entrant le pose, en sortant l'enleve (Ctx::absPath, lu par les
				// rayons d'ombre). Sans matiere absorbante, `insideAbs` reste faux : aucun calcul de plus, l'image
				// d'avant au bit pres.
				c.absPath = NkTracerV3{0.f, 0.f, 0.f};
				bool insideAbs = false;
				for (int32 rebond = 0; rebond <= maxRebonds; ++rebond) {
					NkImpact h;
					++c.rays;
					const bool hit = Tracer(g, o, d, 1e6f, h);
					// (13/11) LE MILIEU PARTICIPANT : un vol libre tire dans la boite (-ln(u) / sigma) ; s'il finit
					// avant la surface (ou le ciel), le chemin DIFFUSE dans le milieu : poids x albedo, lumiere directe
					// au point, nouvelle direction selon la phase. Sinon il passe (la transmittance est la probabilite
					// du passage).
					if (gMiddle.active && !c.probe) {
						float32 t0, t1;
						if (MiddleInterval(o, d, hit ? h.t : 1e30f, t0, t1)) {
							const float32 ts =
								t0 - (float32)math::NkLog((float64)Max(1e-7f, 1.f - r.F())) / gMiddle.sigma;
							if (ts < t1) {
								const NkTracerV3 p = o + d * ts;
								beta = beta * gMiddle.albedo;
								if (insideAbs) // (03/12/2026) le trajet absorbant jusqu'a la diffusion
									beta = Mul(beta, Absorbee(c.absPath, ts));
								if (!aov) {
									aAlb = NkTracerV3{1.f, 1.f, 1.f};
									aNrm = d * -1.f;
									aZ = ts;
									aov = true;
								}
								if (aDir && !dirTaken) {
									*aDir = L; // la lumiere du milieu va a l'indirect (douce, filtree large)
									dirTaken = true;
								}
								L = L + Mul(beta, MiddleDirect(g, c, p, d, r));
								if (rebond == maxRebonds || MiddleMutation() == 3)
									break;
								d = SampleHG(d, GMiddle(), r);
								o = p;
								speculaire = false;
								if (rebond >= 3) {
									const float32 q = Min(0.95f, Max(beta.x, Max(beta.y, beta.z)));
									if (r.F() > q)
										break;
									beta = beta * (1.f / q);
								}
								continue;
							}
						}
					}
					// (03/12/2026) BEER-LAMBERT : le trajet jusqu'a la surface touchee, dans le milieu absorbant
					// (un chemin qui sortirait de l'eau sans en traverser la surface, par une fente du maillage : rien)
					if (insideAbs && hit)
						beta = Mul(beta, Absorbee(c.absPath, h.t));
					if (!hit) {
						if (!c.r->withoutSky)
							L = L + Mul(beta, Ciel(g, d));
						// une sonde ne voit JAMAIS le disque solaire, meme par une vitre : le temps reel
						// eclaire le point du soleil lui-meme (un seul rayon dans le disque ferait une sonde
						// eblouie)
						if ((speculaire || gBenchDiskOnly) && !c.probe && !c.r->withoutSun &&
							Dot(d, c.soleil) >= c.cosSoleil)
							L = L + Mul(beta, c.soleilE * (1.f / (2.f * kPi * (1.f - c.cosSoleil))));
						if (!aov) {
							aAlb = NkTracerV3{1.f, 1.f, 1.f};
							aNrm = d * -1.f;
							aZ = 1e4f;
							aov = true;
						}
						break;
					}
					NkTracerSurface S;
					Surf(g, h, o, d, c.r->withoutMaps, c.r->withoutClearcoat, c.r->argile, S);
					// (10/11) regularisation apres le premier rebond : un reflet net vu PAR un rebond diffus
					// ne fait que des pics (caustiques) que le debruiteur ne sait pas lisser ; le vernis aussi
					if (c.r->regulariser && rebond > 0 && !S.verre) {
						S.rug = Max(S.rug, 0.3f);
						S.vernisRug = Max(S.vernisRug, 0.3f);
					}
					if (speculaire && !c.probe && Luminance(S.emis) > 0.f) {
						NkTracerV3 e = Mul(beta, S.emis);
						if (c.r->regulariser && rebond > 0) {
							const float32 l = Luminance(e);
							if (l > c.r->ecretage)
								e = e * (c.r->ecretage / l);
						}
						L = L + e;
					}
					if (S.verre) {
						// dielectrique lisse n = 1,5 : Fresnel exact, reflexion ou refraction
						const bool entre = Dot(d, S.ng) < 0.f;
						const NkTracerV3 n = entre ? S.ng : S.ng * -1.f;
						// (02/12/2026) l'indice de la matiere quand elle en porte un (l'eau : 1,333) ;
						// sinon le verre, 1,5, les memes constantes qu'avant. (v d'avant, gardee : toujours 1,5.)
						float32 eta = entre ? 1.f / 1.5f : 1.5f;
						if (S.index > 0.5f)
							eta = entre ? 1.f / S.index : S.index;
						const float32 ci = -Dot(d, n);
						const float32 s2 = eta * eta * (1.f - ci * ci);
						float32 F = 1.f;
						NkTracerV3 dt{0.f, 0.f, 0.f};
						if (s2 < 1.f) {
							const float32 ct = Root(1.f - s2);
							const float32 rs = (eta * ci - ct) / (eta * ci + ct),
										  rp = (ci - eta * ct) / (ci + eta * ct);
							F = 0.5f * (rs * rs + rp * rp);
							dt = d * eta + n * (eta * ci - ct);
						}
						// (05/12/2026) LA REGLE DU COMPTE DE L'EMISSION (NkTcSpecVitre) : les rayons d'ombre
						// traversent cette matiere en ligne droite (Transmission) ; une REFRACTION ne rearme pas
						// `speculaire` (le soleil et les sources vus au travers etaient comptes deux fois), une
						// reflexion le rearme
						const bool specRule = NkTcSpecVitre();
						if (r.F() < F) {
							d = d + n * (2.f * ci);
							o = S.p + n * 2e-3f;
							if (specRule)
								speculaire = true;
						} else {
							d = Norm(dt);
							o = S.p - n * 2e-3f;
							beta = Mul(beta, S.albedo);
							// (03/12/2026) refracte dans un dielectrique absorbant : on y entre (son absorption
							// devient celle du chemin) ou on en sort (l'air) ; un dielectrique sans absorption ne
							// change rien
							if (S.absorbe) {
								const bool within = entre != MutationAbsorption(); // (la contre-epreuve : retourne)
								insideAbs = within;
								c.absPath = within ? S.absorption : NkTracerV3{0.f, 0.f, 0.f};
							}
						}
						if (!specRule) // sans la regle : toute traversee rearmait le compte (le comportement d'avant)
							speculaire = true;
						continue;
					}
					if (!aov) {
						aAlb = S.albedo;
						aNrm = S.ns;
						aZ = h.t;
						aov = true;
					}
					const NkTracerV3 wo = d * -1.f;
					NkTracerV3 Ld = Directe(g, c, S, wo, r);
					if (rebond > 0) {
						const float32 l = Luminance(Mul(beta, Ld));
						if (l > c.r->ecretage)
							Ld = Ld * (c.r->ecretage / l);
					}
					L = L + Mul(beta, Ld);
					if (aDir && !dirTaken) {
						*aDir = L;
						dirTaken = true;
					}
					if (rebond == maxRebonds)
						break;
					const NkTracerV3 wi = SampleBsdf(S, wo, r);
					const float32 pdf = PdfBsdf(S, wo, wi);
					if (pdf <= 1e-8f)
						break;
					const NkTracerV3 f = EvalBsdf(g, S, wo, wi);
					if (Luminance(f) <= 0.f)
						break;
					beta = Mul(beta, f * (1.f / pdf));
					// (10/11) seul le verre (un vrai miroir de Dirac) garde la vue du disque solaire et de
					// l'emission : apres un GGX, la lumiere directe les a deja comptes
					speculaire = c.r->regulariser ? false : S.rug < 0.08f;
					if (rebond >= 3) {
						const float32 q = Min(0.95f, Max(beta.x, Max(beta.y, beta.z)));
						if (r.F() > q)
							break;
						beta = beta * (1.f / q);
					}
					o = S.p + S.ng * ((S.trans > 0.f && Dot(S.ng, wi) < 0.f)
										  ? -2e-3f
										  : 2e-3f); // (11/11) transmis : de l'autre cote
					d = wi;
				}
				if (aDir && !dirTaken)
					*aDir = L; // aucun impact diffus (ciel, vitres) : tout est direct
				return L;
			}

			float32 Aces(float32 x) {
				const float32 a = 2.51f, b = 0.03f, c = 2.43f, d = 0.59f, e = 0.14f;
				const float32 y = (x * (a * x + b)) / (x * (c * x + d) + e);
				return y < 0.f ? 0.f : (y > 1.f ? 1.f : y);
			}

			uint8 Srgb8(float32 c) {
				const float32 s =
					c <= 0.0031308f ? 12.92f * c : 1.055f * (float32)math::NkPow((float64)c, 1.0 / 2.4) - 0.055f;
				return (uint8)(int32)(Min(1.f, Max(0.f, s)) * 255.f + 0.5f);
			}
		} // namespace pt_interne

	} // namespace renderer
} // namespace nkentseu
