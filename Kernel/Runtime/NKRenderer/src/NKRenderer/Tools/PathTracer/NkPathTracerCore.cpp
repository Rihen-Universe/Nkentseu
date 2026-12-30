// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkPathTracerCore.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le traceur de chemins (voir l'en-tete). Aucune bibliotheque standard.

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

namespace nkentseu {
	namespace renderer {

		namespace {
			constexpr float32 kPi = 3.14159265358979f;

			struct V3 {
					float32 x, y, z;
			};

			inline V3 Mk(float32 a, float32 b, float32 c) {
				return V3{a, b, c};
			}

			inline V3 operator+(V3 a, V3 b) {
				return V3{a.x + b.x, a.y + b.y, a.z + b.z};
			}

			inline V3 operator-(V3 a, V3 b) {
				return V3{a.x - b.x, a.y - b.y, a.z - b.z};
			}

			inline V3 operator*(V3 a, float32 s) {
				return V3{a.x * s, a.y * s, a.z * s};
			}

			inline V3 Mul(V3 a, V3 b) {
				return V3{a.x * b.x, a.y * b.y, a.z * b.z};
			}

			inline float32 Dot(V3 a, V3 b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			inline V3 Cross(V3 a, V3 b) {
				return V3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
			}

			inline float32 Root(float32 x) {
				return math::NkSqrt(x > 0.f ? x : 0.f);
			}

			inline V3 Norm(V3 a) {
				const float32 l = Root(Dot(a, a));
				return l > 1e-20f ? a * (1.f / l) : V3{0.f, 1.f, 0.f};
			}

			inline float32 Lum(V3 c) {
				return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z;
			}

			inline float32 Min(float32 a, float32 b) {
				return a < b ? a : b;
			}

			inline float32 Max(float32 a, float32 b) {
				return a > b ? a : b;
			}

			inline float32 Abs(float32 a) {
				return a < 0.f ? -a : a;
			}

			inline void Base(V3 n, V3 &t, V3 &b) {
				const V3 a = Abs(n.y) < 0.9f ? V3{0.f, 1.f, 0.f} : V3{1.f, 0.f, 0.f};
				t = Norm(Cross(a, n));
				b = Cross(n, t);
			}

			// PCG32 (O'Neill 2014)
			struct Rng {
					uint64 s;

					uint32 Next() {
						const uint64 old = s;
						s = old * 6364136223846793005ULL + 1442695040888963407ULL;
						const uint32 x = (uint32)(((old >> 18u) ^ old) >> 27u);
						const uint32 r = (uint32)(old >> 59u);
						return (x >> r) | (x << ((0u - r) & 31u));
					}

					float32 F() {
						return (float32)(Next() >> 8) * (1.f / 16777216.f);
					}
			};

			inline uint64 Blend(uint64 x) {
				x ^= x >> 33;
				x *= 0xff51afd7ed558ccdULL;
				x ^= x >> 33;
				x *= 0xc4ceb9fe1a85ec53ULL;
				x ^= x >> 33;
				return x;
			}

			struct Triangle {
					V3 v0, e1, e2;
					uint32 i0, i1, i2;
					int32 mat;
			};

			struct Node {
					float32 mn[3], mx[3];
					int32 g;  // feuille : premier triangle ; sinon : enfant gauche (droit = g + 1)
					int32 nb; // > 0 : feuille
			};

			struct Map {
					int32 w = 0, h = 0;
					NkVector<uint8> rgb;
					float32 moy[3] = {1.f, 1.f, 1.f};
			};

			// (11/11/2026, nkcraft-arbres) UNE CARTE D'OBJET (NkScMateriau::carte) : RGBA, lue aux UV du maillage
			struct ObjectMap {
					int32 w = 0, h = 0;
					NkVector<uint8> rgba;
					char path[600] = {0}; ///< la cle : le chemin (et, pour une photo, « couleur|orm »)
					/// (13/11/2026) une PHOTO CC0 (NkMatieresPhoto) : l'alpha porte la RUGOSITE (orm.g de la carte
					/// cuite), pas un masque -- la matiere a photo n'a pas de seuil d'alpha
					bool rugA = false;
					/// (13/11) metres par repetition (NkScMateriau::scaleMap) : les UV divisees ; 0 : telles quelles
					float32 scale = 0.f;
			};

			constexpr int32 kGrK = 16; // (04/12/2026) lampes par case de la grille des lampes

			struct Scene {
					bool isReady = false;
					NkScArchviz s;
					NkVector<Triangle> tris;
					NkVector<Node> noeuds;
					NkVector<uint32> order;
					Map cartes[NK_MaterialClass_Count];
					NkVector<ObjectMap> cobj; ///< (11/11) les cartes d'objet chargees
					NkVector<int32> mapOf;	  ///< (11/11) par matiere : sa carte d'objet dans `cobj`, -1 aucune
					NkVector<int32> normalOf; ///< (13/11) par matiere : sa carte NORMALE (photo) dans `cobj`, -1 aucune
					float32 lin[256];
					NkVector<float32> cdfSources;
					float32 totalPower = 0.f;
					// (04/12/2026) LA GRILLE DES LAMPES (NK_TRACEUR_GRILLE_LAMPES=<cote d'une case, m>, opt-in ;
					// voir GrilleDesLampes) : par case, les kGrK lampes qui eclairent VRAIMENT la case (puissance / d2
					// x visibilite mesuree), cumul normalise ; une candidate RIS sur grAlpha y est tiree, les autres
					// selon la puissance (le melange garde l'estimateur sans biais). Sans la variable : grille = false,
					// rien ne change.
					bool grille = false;
					bool grilleMutation = false; // contre-epreuve : le poids ignore le melange (biais attendu)
					float32 grMin[3] = {0.f, 0.f, 0.f};
					float32 grCase = 1.f;
					int32 grN[3] = {0, 0, 0};
					float32 grAlpha = 0.75f;
					NkVector<int32> grIdx;		 ///< ncases x kGrK, -1 : vide
					NkVector<float32> grCdf;	 ///< ncases x kGrK, cumul normalise (le dernier rempli vaut 1)
					bool mutationBanc = false;	 // contre-epreuve du banc : Lambert sans 1/pi
					bool mutationVernis = false; // (10/11) contre-epreuve : la base n'est plus attenuee par le vernis
			};

			Scene &G() {
				static Scene g;
				return g;
			}

			uint64 gNonFinis = 0; // echantillons ecartes (NaN, infini) depuis le dernier rendu
			// compteurs de traversee (par fil) : noeuds visites, triangles testes
			thread_local uint64 tNoeuds = 0, tTris = 0;
			uint64 gNoeuds = 0, gTriangles = 0;

			// ── BVH (SAH a casiers) ─────────────────────────────────────────────
			struct Boite {
					float32 mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f};

					void Added(const float32 *p) {
						for (int32 a = 0; a < 3; ++a) {
							mn[a] = Min(mn[a], p[a]);
							mx[a] = Max(mx[a], p[a]);
						}
					}

					void Added(const Boite &b) {
						for (int32 a = 0; a < 3; ++a) {
							mn[a] = Min(mn[a], b.mn[a]);
							mx[a] = Max(mx[a], b.mx[a]);
						}
					}

					float32 Aire() const {
						const float32 d0 = mx[0] - mn[0], d1 = mx[1] - mn[1], d2 = mx[2] - mn[2];
						if (d0 < 0.f)
							return 0.f;
						return 2.f * (d0 * d1 + d1 * d2 + d2 * d0);
					}
			};

			void TriangleBox(const Triangle &t, Boite &b) {
				const float32 a[3] = {t.v0.x, t.v0.y, t.v0.z};
				const float32 p1[3] = {t.v0.x + t.e1.x, t.v0.y + t.e1.y, t.v0.z + t.e1.z};
				const float32 p2[3] = {t.v0.x + t.e2.x, t.v0.y + t.e2.y, t.v0.z + t.e2.z};
				b.Added(a);
				b.Added(p1);
				b.Added(p2);
			}

			float32 Centre(const Triangle &t, int32 a) {
				const float32 v0 = a == 0 ? t.v0.x : (a == 1 ? t.v0.y : t.v0.z);
				const float32 e1 = a == 0 ? t.e1.x : (a == 1 ? t.e1.y : t.e1.z);
				const float32 e2 = a == 0 ? t.e2.x : (a == 1 ? t.e2.y : t.e2.z);
				return v0 + (e1 + e2) * (1.f / 3.f);
			}

			// remplit le noeud `ni` (deja alloue) ; les deux enfants sont alloues COTE A COTE
			// avant de descendre (la traversee lit le droit en g + 1)
			void Build(Scene &g, int32 ni, int32 begin, int32 end, int32 prof) {
				Boite b, bc;
				for (int32 i = begin; i < end; ++i) {
					TriangleBox(g.tris[g.order[(usize)i]], b);
					float32 c[3];
					for (int32 a = 0; a < 3; ++a)
						c[a] = Centre(g.tris[g.order[(usize)i]], a);
					bc.Added(c);
				}
				Node nd;
				for (int32 a = 0; a < 3; ++a) {
					nd.mn[a] = b.mn[a];
					nd.mx[a] = b.mx[a];
				}
				const int32 n = end - begin;
				if (n <= 4 || prof > 60) {
					nd.g = begin;
					nd.nb = n;
					g.noeuds[(usize)ni] = nd;
					return;
				}
				// la meilleure coupe : 3 axes x 12 casiers, cout = aire x nombre
				const int32 kC = 12;
				float32 best = 1e30f;
				int32 axe = -1, cut = 0;
				for (int32 a = 0; a < 3; ++a) {
					const float32 lo = bc.mn[a], hi = bc.mx[a];
					if (hi - lo < 1e-6f)
						continue;
					Boite bb[kC];
					int32 cnt[kC] = {0};
					for (int32 i = begin; i < end; ++i) {
						const Triangle &t = g.tris[g.order[(usize)i]];
						int32 k = (int32)((Centre(t, a) - lo) / (hi - lo) * (float32)kC);
						k = k < 0 ? 0 : (k >= kC ? kC - 1 : k);
						++cnt[k];
						TriangleBox(t, bb[k]);
					}
					for (int32 c = 1; c < kC; ++c) {
						Boite l, r;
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
						const float32 cout = l.Aire() * (float32)nl + r.Aire() * (float32)nr;
						if (cout < best) {
							best = cout;
							axe = a;
							cut = c;
						}
					}
				}
				int32 middle = (begin + end) / 2;
				if (axe >= 0 && best < b.Aire() * (float32)n) {
					const float32 lo = bc.mn[axe], hi = bc.mx[axe];
					int32 i = begin, j = end - 1;
					while (i <= j) {
						int32 k = (int32)((Centre(g.tris[g.order[(usize)i]], axe) - lo) / (hi - lo) * (float32)kC);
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
					g.noeuds[(usize)ni] = nd;
					return;
				}
				const int32 left = (int32)g.noeuds.Size();
				g.noeuds.PushBack(Node{});
				g.noeuds.PushBack(Node{});
				nd.g = left;
				nd.nb = 0;
				g.noeuds[(usize)ni] = nd;
				Build(g, left, begin, middle, prof + 1);
				Build(g, left + 1, middle, end, prof + 1);
			}

			struct Impact {
					float32 t = 1e30f, b1 = 0.f, b2 = 0.f;
					int32 sorting = -1;
			};

			inline bool RayBox(const Node &n, V3 o, V3 inv, float32 tmax, float32 &tEntry) {
				float32 t0 = (n.mn[0] - o.x) * inv.x, t1 = (n.mx[0] - o.x) * inv.x;
				float32 tn = Min(t0, t1), tf = Max(t0, t1);
				t0 = (n.mn[1] - o.y) * inv.y;
				t1 = (n.mx[1] - o.y) * inv.y;
				tn = Max(tn, Min(t0, t1));
				tf = Min(tf, Max(t0, t1));
				t0 = (n.mn[2] - o.z) * inv.z;
				t1 = (n.mx[2] - o.z) * inv.z;
				tn = Max(tn, Min(t0, t1));
				tf = Min(tf, Max(t0, t1));
				tEntry = tn;
				return tf >= Max(tn, 0.f) && tn < tmax;
			}

			// (13/11/2026) LE MILIEU PARTICIPANT (la lumiere volumetrique : brouillard, rayons de soleil, poussiere) --
			// un milieu HOMOGENE dans une boite : coefficient d'extinction `sigma` (par metre), albedo de diffusion,
			// phase de Henyey-Greenstein `g`. Pose pour un rendu (NkTcSettings.volDensite > 0), lu par Chemin et
			// Transmission.
			struct Middle {
					bool active = false;
					float32 sigma = 0.f, albedo = 0.9f, g = 0.3f;
					V3 mn{0.f, 0.f, 0.f}, mx{0.f, 0.f, 0.f};
			};

			Middle gMiddle;

			// l'intervalle [t0, t1] du rayon dans la boite du milieu, borne a [0, tmax] ; faux s'il est vide
			inline bool MiddleInterval(V3 o, V3 d, float32 tmax, float32 &t0, float32 &t1) {
				const float32 ix = 1.f / (Abs(d.x) > 1e-12f ? d.x : 1e-12f),
							  iy = 1.f / (Abs(d.y) > 1e-12f ? d.y : 1e-12f),
							  iz = 1.f / (Abs(d.z) > 1e-12f ? d.z : 1e-12f);
				float32 a = (gMiddle.mn.x - o.x) * ix, b = (gMiddle.mx.x - o.x) * ix;
				float32 tn = Min(a, b), tf = Max(a, b);
				a = (gMiddle.mn.y - o.y) * iy;
				b = (gMiddle.mx.y - o.y) * iy;
				tn = Max(tn, Min(a, b));
				tf = Min(tf, Max(a, b));
				a = (gMiddle.mn.z - o.z) * iz;
				b = (gMiddle.mx.z - o.z) * iz;
				tn = Max(tn, Min(a, b));
				tf = Min(tf, Max(a, b));
				t0 = Max(tn, 0.f);
				t1 = Min(tf, tmax);
				return t1 > t0;
			}

			// la transmittance du milieu le long d'un segment [0, tmax] (l'ombre a travers le brouillard)
			inline float32 TrMedium(V3 o, V3 d, float32 tmax) {
				float32 t0, t1;
				if (!gMiddle.active || !MiddleInterval(o, d, tmax, t0, t1))
					return 1.f;
				return math::NkExp(-gMiddle.sigma * (t1 - t0));
			}

			// la phase de Henyey-Greenstein (par steradian) ; `c` : cosinus entre la propagation entrante et sortante
			inline float32 PhaseHG(float32 c, float32 gg) {
				const float32 den = 1.f + gg * gg - 2.f * gg * c;
				return (1.f - gg * gg) / (4.f * kPi * den * Root(Max(den, 1e-6f)));
			}

			inline bool MT(const Triangle &t, V3 o, V3 d, float32 tmin, float32 tmax, float32 &tt, float32 &u,
						   float32 &v) {
				const V3 p = Cross(d, t.e2);
				const float32 det = Dot(t.e1, p);
				if (Abs(det) < 1e-14f)
					return false;
				const float32 inv = 1.f / det;
				const V3 s = o - t.v0;
				u = Dot(s, p) * inv;
				if (u < 0.f || u > 1.f)
					return false;
				const V3 q = Cross(s, t.e1);
				v = Dot(d, q) * inv;
				if (v < 0.f || u + v > 1.f)
					return false;
				tt = Dot(t.e2, q) * inv;
				return tt > tmin && tt < tmax;
			}

			V3 Inv(V3 d) {
				return V3{1.f / (Abs(d.x) > 1e-12f ? d.x : 1e-12f), 1.f / (Abs(d.y) > 1e-12f ? d.y : 1e-12f),
						  1.f / (Abs(d.z) > 1e-12f ? d.z : 1e-12f)};
			}

			// (11/11/2026, nkcraft-arbres) LE TEXEL DE LA CARTE D'OBJET de la matiere du triangle `t` aux
			// barycentriques (b1, b2) : UV du maillage, repetees, v = 0 en HAUT de l'image (convention des
			// primitives et de l'atelier ; les cartes procedurales, elles, se lisent v = 0 en bas). nullptr sans carte.
			// Le meme calcul que TexelObjet de traceur_chemins.comp.nksl.
			inline const uint8 *MapTexel(const Scene &g, int32 ic, const Triangle &t, float32 b1, float32 b2);

			inline const uint8 *TexelObjet(const Scene &g, const Triangle &t, float32 b1, float32 b2) {
				const int32 ic = (t.mat >= 0 && (usize)t.mat < g.mapOf.Size()) ? g.mapOf.Data()[t.mat] : -1;
				return MapTexel(g, ic, t, b1, b2);
			}

			// (13/11) la meme lecture pour toute carte de `cobj` (la normale d'une photo : g.normalOf)
			inline const uint8 *MapTexel(const Scene &g, int32 ic, const Triangle &t, float32 b1, float32 b2) {
				if (ic < 0 || (usize)ic >= g.cobj.Size())
					return nullptr;
				const ObjectMap &c = g.cobj.Data()[ic];
				const float32 *UV = g.s.UV.Data();
				const float32 w0 = 1.f - b1 - b2;
				const float32 ie = c.scale > 0.f ? 1.f / c.scale : 1.f; // (13/11) une photo : metres -> repetitions
				const float32 u = (UV[t.i0 * 2] * w0 + UV[t.i1 * 2] * b1 + UV[t.i2 * 2] * b2) * ie;
				const float32 v = (UV[t.i0 * 2 + 1] * w0 + UV[t.i1 * 2 + 1] * b1 + UV[t.i2 * 2 + 1] * b2) * ie;
				float32 fu = u - (float32)(int32)u, fv = v - (float32)(int32)v;
				if (fu < 0.f)
					fu += 1.f;
				if (fv < 0.f)
					fv += 1.f;
				int32 x = (int32)(fu * (float32)c.w), y = (int32)(fv * (float32)c.h);
				x = x < 0 ? 0 : (x >= c.w ? c.w - 1 : x);
				y = y < 0 ? 0 : (y >= c.h ? c.h - 1 : y);
				return c.rgba.Data() + ((usize)y * (usize)c.w + (usize)x) * 4u;
			}

			/// LE MASQUE : faux si l'impact tombe sur un texel plus transparent que le seuil de la matiere
			/// (une feuille detouree : le rayon passe a cote de la feuille, dans la carte).
			inline bool AlphaPasse(const Scene &g, const Triangle &t, float32 b1, float32 b2) {
				const float32 threshold = g.s.mats.Data()[t.mat].mask;
				if (threshold <= 0.f)
					return true;
				const uint8 *px = TexelObjet(g, t, b1, b2);
				return px == nullptr || (float32)px[3] >= threshold * 255.f;
			}

			bool Tracer(const Scene &g, V3 o, V3 d, float32 tmax, Impact &h) {
				if (g.noeuds.Empty())
					return false;
				const V3 inv = Inv(d);
				// pointeurs nus : operator[] de NkVector garde une assertion (la traversee en paie des millions)
				const Node *NO = g.noeuds.Data();
				const uint32 *OR = g.order.Data();
				const Triangle *TR = g.tris.Data();
				int32 stack[96];
				int32 np = 0;
				stack[np++] = 0;
				h.t = tmax;
				h.sorting = -1;
				while (np > 0) {
					const Node &n = NO[stack[--np]];
					++tNoeuds;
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

			// (03/12/2026) LA LOI DE BEER-LAMBERT : la transmittance de `l` metres d'un milieu d'absorption
			// `s` (1/m, par canal) ; le meme calcul que Absorbee du nuanceur
			inline V3 Absorbee(V3 s, float32 l) {
				return Mk(math::NkExp(-s.x * l), math::NkExp(-s.y * l), math::NkExp(-s.z * l));
			}

			// (03/12/2026) LA CONTRE-EPREUVE du banc de l'absorption, lue une fois : NK_ABSORPTION_MUTATION=1
			// retourne l'entree et la sortie (le milieu pose du MAUVAIS cote de la surface, au chemin et aux rayons
			// d'ombre) ; sans la variable : faux. Le nuanceur fait de meme (NK_ABSORPTION_MUTATION defini par
			// NkTracerGPU.cpp).
			bool MutationAbsorption() {
				static const bool m = env::GetEnvVar("NK_ABSORPTION_MUTATION") != nullptr;
				return m;
			}

			// (05/12/2026) LE BANC DE LA VITRE SEUL (NkTcBancVitre) : vrai, le soleil n'est plus tire par la
			// lumiere directe et le chemin le compte quand un rebond tombe dans son disque, apres tout rebond
			// (l'estimateur du seul rebond, sans rayon d'ombre : la reference de la regle du compte). Faux hors du banc
			// : rien ne change.
			bool gBenchDiskOnly = false;
			// Transmission le long d'un segment : 0 si un opaque le coupe ; le verre (mince)
			// laisse passer (1 - F normal) x teinte.
			// (03/12/2026) `sig0` : l'absorption du milieu ou part le rayon (Ctx::absPath) ; non nul, les
			// dielectriques absorbants traverses comptent aussi leur volume (Beer-Lambert, l'entree et la sortie lues
			// sur la normale) ; nul (le defaut : sondes, temps reel, portails) : le calcul d'avant, au bit pres.
			V3 TransmissionSurfaces(const Scene &g, V3 o, V3 d, float32 tmax, const V3 *sig0 = nullptr);
			int32 CaseGrille(const Scene &g, V3 p);			 // (04/12/2026) la grille des lampes
			float32 QCase(const Scene &g, int32 c, int32 i); // (04/12/2026)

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
			V3 Transmission(const Scene &g, V3 o, V3 d, float32 tmax, const V3 *sig0 = nullptr) {
				const V3 ts = TransmissionSurfaces(g, o, d, tmax, sig0);
				const bool mutation = MiddleMutation() == 1;
				if (!gMiddle.active || mutation || (ts.x <= 0.f && ts.y <= 0.f && ts.z <= 0.f))
					return ts;
				return ts * TrMedium(o, d, tmax);
			}

			V3 TransmissionSurfaces(const Scene &g, V3 o, V3 d, float32 tmax, const V3 *sig0) {
				V3 tr{1.f, 1.f, 1.f};
				// (03/12/2026) LE VOLUME TRAVERSE, sans tri des impacts (le parcours de la BVH n'est pas
				// ordonne) : la profondeur optique tau = tmax x sigmaFin + somme(sorties) sigma t - somme(entrees)
				// sigma t, sigmaFin = sig0 + somme(entrees) sigma - somme(sorties) sigma (le milieu au bout du
				// segment). Parti dans l'eau et sorti a t : tau = sigma t ; entre a t vers une lampe noyee : sigma
				// (tmax - t).
				const bool vol = sig0 != nullptr;
				V3 sE{0.f, 0.f, 0.f}, sX{0.f, 0.f, 0.f}, tE{0.f, 0.f, 0.f}, tX{0.f, 0.f, 0.f};
				bool absorbant = vol && (sig0->x > 0.f || sig0->y > 0.f || sig0->z > 0.f);
				const V3 inv = Inv(d);
				const Node *NO = g.noeuds.Data();
				const uint32 *OR = g.order.Data();
				const Triangle *TR = g.tris.Data();
				const NkScMateriau *MA = g.s.mats.Data();
				int32 stack[96];
				int32 np = 0;
				stack[np++] = 0;
				while (np > 0) {
					const Node &n = NO[stack[--np]];
					++tNoeuds;
					float32 te;
					if (!RayBox(n, o, inv, tmax, te))
						continue;
					if (n.nb > 0) {
						for (int32 i = 0; i < n.nb; ++i) {
							const Triangle &t = TR[OR[n.g + i]];
							float32 tt, u, v;
							++tTris;
							if (!MT(t, o, d, 1e-4f, tmax, tt, u, v))
								continue;
							if (!AlphaPasse(g, t, u, v))
								continue; // (11/11) l'ombre d'une feuille detouree suit son contour
							const NkScMateriau &m = MA[t.mat];
							if (m.transmission > 0.5f) {
								tr = Mul(tr, Mk(m.color[0], m.color[1], m.color[2]) * 0.96f);
								if (Lum(tr) < 1e-3f)
									return V3{0.f, 0.f, 0.f};
								// (03/12/2026) un dielectrique absorbant : entree ou sortie, lue sur la normale
								// geometrique tournee du cote de la normale lissee (comme Surf)
								if (vol && (m.absorption[0] > 0.f || m.absorption[1] > 0.f || m.absorption[2] > 0.f)) {
									const float32 *N = g.s.N.Data();
									const float32 w0 = 1.f - u - v;
									const V3 nl = Mk(N[t.i0 * 3] * w0 + N[t.i1 * 3] * u + N[t.i2 * 3] * v,
													 N[t.i0 * 3 + 1] * w0 + N[t.i1 * 3 + 1] * u + N[t.i2 * 3 + 1] * v,
													 N[t.i0 * 3 + 2] * w0 + N[t.i1 * 3 + 2] * u + N[t.i2 * 3 + 2] * v);
									V3 ng = Cross(t.e1, t.e2);
									if (Dot(ng, nl) < 0.f)
										ng = ng * -1.f;
									const V3 s = Mk(m.absorption[0], m.absorption[1], m.absorption[2]);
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
								return V3{0.f, 0.f, 0.f};
						}
					} else if (np < 94) {
						stack[np++] = n.g;
						stack[np++] = n.g + 1;
					}
				}
				if (absorbant) {
					const V3 end = *sig0 + sE - sX;
					const V3 tau = Mk(Max(0.f, end.x), Max(0.f, end.y), Max(0.f, end.z)) * tmax + tX - tE;
					tr = Mul(tr, Absorbee(Mk(Max(0.f, tau.x), Max(0.f, tau.y), Max(0.f, tau.z)), 1.f));
				}
				return tr;
			}

			// ── matieres ──────────────────────────────────────────────────────────
			struct Surface {
					V3 p, ng, ns, albedo, emis;
					float32 rug, metal;
					float32 lustre = 0.f, lustreRug = 0.4f; // (10/11) le lustre des fibres (tissu, velours)
					// (10/11) le vernis (clearcoat, normale lisse ns) et la normale de la BASE `nb`
					// (inclinee par les paillettes ; = ns sans paillettes)
					float32 vernis = 0.f, vernisRug = 0.03f;
					V3 nb;
					bool verre;
					int32 mat;
					// (11/11) la feuille mince : la part transmise en diffus par l'autre face (0 : opaque)
					float32 trans = 0.f;
					// (02/12/2026) l'indice du dielectrique (NkScMateriau::indice) ; 0 : le verre, 1,5
					float32 indice = 0.f;
					// (03/12/2026) l'absorption en volume du dielectrique (NkScMateriau::absorption, 1/m) et
					// son drapeau (une composante > 0) ; faux : la traversee ne change pas le milieu du chemin, comme
					// avant
					V3 absorption{0.f, 0.f, 0.f};
					bool absorbe = false;
			};

			// (10/11/2026) LES PAILLETTES : une cellule cubique de cote `taille` (monde) = une paillette, de
			// normale tiree au hasard autour de n (amplitude 0,6 x quantite par axe, cube [-1, 1]^3). Le
			// meme hachage que traceur_chemins.comp.nksl (entiers 32 bits) : memes paillettes des deux cotes.
			constexpr float32 kPaillettesIncl = kNkCpInclinaison; // NkPeintureCarrosserie.h

			inline uint32 PcgPaillette(uint32 &e) {
				e = e * 747796405u + 2891336453u;
				const uint32 w = ((e >> ((e >> 28u) + 4u)) ^ e) * 277803737u;
				return (w >> 22u) ^ w;
			}

			V3 FlakeNormal(V3 p, V3 n, float32 quantite, float32 size) {
				const float32 inv = 1.f / size;
				const int32 ix = (int32)math::NkFloor(p.x * inv), iy = (int32)math::NkFloor(p.y * inv),
							iz = (int32)math::NkFloor(p.z * inv);
				uint32 e = ((uint32)ix * 73856093u) ^ ((uint32)iy * 19349663u) ^ ((uint32)iz * 83492791u);
				const float32 k = kPaillettesIncl * quantite;
				const float32 rx = (float32)(PcgPaillette(e) >> 8u) * (1.f / 16777216.f) * 2.f - 1.f;
				const float32 ry = (float32)(PcgPaillette(e) >> 8u) * (1.f / 16777216.f) * 2.f - 1.f;
				const float32 rz = (float32)(PcgPaillette(e) >> 8u) * (1.f / 16777216.f) * 2.f - 1.f;
				const V3 t = Norm(n + Mk(rx, ry, rz) * k);
				// une paillette ne se retourne pas : trop couchee, elle reprend la normale lisse
				return Dot(t, n) > 0.1f ? t : n;
			}

			// (10/11) l'argile : albedo et rugosite de la maquette blanche (le meme chiffre que le nuanceur GPU et le
			// temps reel)
			constexpr float32 kArgileAlbedo = 0.8f;
			constexpr float32 kArgileRug = 0.6f;

			void Surf(const Scene &g, const Impact &h, V3 o, V3 d, bool withoutMaps, bool withoutClearcoat, bool argile,
					  Surface &S) {
				const Triangle &t = g.tris.Data()[h.sorting];
				const float32 w0 = 1.f - h.b1 - h.b2;
				S.p = o + d * h.t;
				const float32 *N = g.s.N.Data();
				V3 ns = Mk(N[t.i0 * 3] * w0 + N[t.i1 * 3] * h.b1 + N[t.i2 * 3] * h.b2,
						   N[t.i0 * 3 + 1] * w0 + N[t.i1 * 3 + 1] * h.b1 + N[t.i2 * 3 + 1] * h.b2,
						   N[t.i0 * 3 + 2] * w0 + N[t.i1 * 3 + 2] * h.b1 + N[t.i2 * 3 + 2] * h.b2);
				ns = Norm(ns);
				V3 ng = Norm(Cross(t.e1, t.e2));
				if (Dot(ng, ns) < 0.f)
					ng = ng * -1.f;
				const NkScMateriau &m = g.s.mats.Data()[t.mat];
				S.mat = t.mat;
				S.verre = m.transmission > 0.5f;
				S.indice = m.indice;												  // (02/12/2026)
				S.absorption = Mk(m.absorption[0], m.absorption[1], m.absorption[2]); // (03/12/2026)
				S.absorbe = S.verre && (m.absorption[0] > 0.f || m.absorption[1] > 0.f || m.absorption[2] > 0.f);
				S.rug = Max(m.rugosite, 0.03f);
				S.metal = m.metal;
				S.albedo = Mk(m.color[0], m.color[1], m.color[2]);
				S.emis = S.albedo * m.emission;
				S.lustre = m.lustre;
				S.lustreRug = m.lustreRug;
				if (!withoutMaps && m.classe >= 0 && m.classe < NK_MaterialClass_Count && g.cartes[m.classe].w > 0) {
					const Map &c = g.cartes[m.classe];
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
					if (NkMatiereDe(m.classe).ownColor) {
						// carte a COULEUR PROPRE (herbe) : ses teintes, a la luminance de la matiere. La
						// diviser canal par canal virait la terre au mauve (lu sur `tc1`).
						const float32 k = Lum(S.albedo) / Max(0.02f, Lum(Mk(c.moy[0], c.moy[1], c.moy[2])));
						S.albedo = Mk(Min(0.98f, g.lin[px[0]] * k), Min(0.98f, g.lin[px[1]] * k),
									  Min(0.98f, g.lin[px[2]] * k));
					} else
						S.albedo = Mk(Min(0.98f, S.albedo.x * g.lin[px[0]] / c.moy[0]),
									  Min(0.98f, S.albedo.y * g.lin[px[1]] / c.moy[1]),
									  Min(0.98f, S.albedo.z * g.lin[px[2]] / c.moy[2]));
				}
				// (11/11/2026) LA CARTE DE L'OBJET : texel x couleur, comme le temps reel (texture x teinte)
				if (!withoutMaps)
					if (const uint8 *px = TexelObjet(g, t, h.b1, h.b2)) {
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
							V3 T = (t.e1 * dv2 - t.e2 * dv1) * (1.f / det);
							T = T - ns * Dot(ns, T);
							if (Dot(T, T) > 1e-12f) {
								T = Norm(T);
								const V3 B = Cross(ns, T);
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
						S.nb = FlakeNormal(S.p, S.ns, m.paillettes, NkCpFlakeSize(m.paillettesDensite));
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

			inline bool EnergyBefore(); // (28/12/2026) NK_ENERGIE_AVANT=1 : la loi d'avant, definie plus bas

			// GGX (Trowbridge-Reitz), Smith separable, Schlick
			inline float32 DGgx(float32 nh, float32 a2) {
				const float32 d = nh * nh * (a2 - 1.f) + 1.f;
				// (28/12/2026) ESSAYE ET RETIRE : le garde-fou 1e-12 remplace par 1e-18 (hypothese : il fausse
				// D pour un vernis de rugosite 0,03). Le four blanc du vernis n'a pas bouge d'un chiffre (1,0377) :
				// refute.
				return a2 / (kPi * d * d + 1e-12f);
			}

			inline float32 G1(float32 nx, float32 a2) {
				return 2.f * nx / (nx + Root(a2 + (1.f - a2) * nx * nx) + 1e-12f);
			}

			inline V3 Schlick(V3 f0, float32 c) {
				const float32 k = (1.f - c);
				const float32 k5 = k * k * k * k * k;
				return f0 + (V3{1.f, 1.f, 1.f} - f0) * k5;
			}

			// (28/12/2026) LA CONSERVATION DE L'ENERGIE DE LA BASE. Le four blanc a plusieurs rebonds
			// (FurnaceBounces) mesurait : metal mat 0,31 (le GGX a une seule diffusion perd 69 %), dielectrique
			// brillant 1,036 et lustre 1,357 dans un creux (deux GAINS). Trois corrections, les memes dans
			// traceur_chemins.comp.nksl (Include/NkEnergie.glsli) :
			//   (c) un lobe de compensation de la diffusion multiple (Kulla et Conty 2017) :
			//       Fms (1 - E(mu_o)) (1 - E(mu_i)) / (pi (1 - Eavg)), Fms = Favg^2 Eavg / (1 - Favg (1 - Eavg)) ;
			//   (b) le diffus couple au reflet par son albedo directionnel, au lieu de 1 - F(wo.h) :
			//       albedo (1 - Es(mu_o)) (1 - Es(mu_i)) / (pi (1 - Esavg)), Es = l'albedo du reflet dielectrique (F0
			//       0,04) ;
			//   (a) le lustre retire a la base ce qu'il renvoie : base x min(1 - s L(mu_o), 1 - s L(mu_i)).
			// E, B, L : tables de NkEnergyTables.h (integration numerique de ces lobes-ci). NK_ENERGIE_AVANT=1 : la loi
			// d'avant, au bit (la contre-epreuve : le four blanc rougit).
			inline bool EnergyBefore() {
				static const bool sBefore = [] {
					const char *v = env::GetEnvVar("NK_ENERGIE_AVANT");
					return v != nullptr && v[0] == '1';
				}();
				return sBefore;
			}

			// lecture bilineaire d'une table de `rows` rangees de 16 valeurs : x de 0 a 1 sur les 16 noeuds, y sur les
			// rangees
			inline float32 EnergyRead(const float32 *t, int32 rows, float32 x, float32 y) {
				const float32 fx = Min(Max(x, 0.f), 1.f) * 15.f, fy = Min(Max(y, 0.f), 1.f) * (float32)(rows - 1);
				const int32 x0 = (int32)fx < 14 ? (int32)fx : 14, y0 = (int32)fy < rows - 2 ? (int32)fy : rows - 2;
				const float32 tx = fx - (float32)x0, ty = fy - (float32)y0;
				const float32 *a = t + y0 * 16 + x0, *b = a + 16;
				return (a[0] * (1.f - tx) + a[1] * tx) * (1.f - ty) + (b[0] * (1.f - tx) + b[1] * tx) * ty;
			}

			inline float32 EnergyMu(float32 mu) {
				return (mu - 0.02f) / 0.98f;
			}

			inline float32 EnergyRug(float32 rug) {
				return (rug - 0.05f) / 0.95f;
			}

			inline float32 EnergyE(float32 mu, float32 rug) {
				return EnergyRead(kNkEnergyE, 16, EnergyMu(mu), EnergyRug(rug));
			}

			inline float32 EnergyB(float32 mu, float32 rug) {
				return EnergyRead(kNkEnergyB, 16, EnergyMu(mu), EnergyRug(rug));
			}

			inline float32 EnergyAvg(const float32 *t, float32 rug) {
				const float32 f = Min(Max(EnergyRug(rug), 0.f), 1.f) * 15.f;
				const int32 i = (int32)f < 14 ? (int32)f : 14;
				return t[i] * (1.f - (f - (float32)i)) + t[i + 1] * (f - (float32)i);
			}

			inline float32 EnergyL(float32 mu, float32 al) {
				return EnergyRead(kNkEnergyL, 8, EnergyMu(mu), (al - 0.07f) / 0.93f);
			}

			// le facteur de la diffusion multiple pour une reflectance moyenne Favg
			inline float32 EnergyFms(float32 favg, float32 eavg) {
				return favg * favg * eavg / Max(1e-4f, 1.f - favg * (1.f - eavg));
			}

			// l'albedo du reflet dielectrique (F0 = 0,04), diffusion multiple comprise, vu sous mu
			inline float32 EnergyDielectric(float32 mu, float32 rug) {
				const float32 e = EnergyE(mu, rug), b = EnergyB(mu, rug);
				const float32 fms = EnergyFms(0.04f + 0.96f / 21.f, EnergyAvg(kNkEnergyEavg, rug));
				return 0.04f * (e - b) + b + fms * (1.f - e);
			}

			inline float32 EnergyDielectricAvg(float32 rug) {
				const float32 e = EnergyAvg(kNkEnergyEavg, rug), b = EnergyAvg(kNkEnergyBavg, rug);
				return 0.04f * (e - b) + b + EnergyFms(0.04f + 0.96f / 21.f, e) * (1.f - e);
			}

			// BSDF opaque de la BASE : valeur f x cos(wi), autour de la normale `n` (S.ns, ou la normale
			// de la paillette S.nb). Avec n = S.ns : le calcul d'avant, au bit pres.
			V3 EvalBase(const Scene &g, const Surface &S, V3 n, V3 wo, V3 wi) {
				const float32 nl = Dot(n, wi), nv = Dot(n, wo);
				if (nl <= 0.f || nv <= 0.f || Dot(S.ng, wi) <= 0.f)
					return V3{0.f, 0.f, 0.f};
				const V3 f0 = Schlick(V3{0.04f, 0.04f, 0.04f}, 1.f) * (1.f - S.metal) + S.albedo * S.metal;
				const V3 h = Norm(wo + wi);
				const float32 a2 = (S.rug * S.rug) * (S.rug * S.rug);
				const V3 F = Schlick(f0, Max(0.f, Dot(wo, h)));
				const float32 spec = DGgx(Max(0.f, Dot(n, h)), a2) * G1(nl, a2) * G1(nv, a2) / (4.f * nl * nv + 1e-8f);
				const float32 invPi = g.mutationBanc ? 1.f : 1.f / kPi;
				const V3 kd = Mul(S.albedo, V3{1.f, 1.f, 1.f} - F) * ((1.f - S.metal) * invPi);
				V3 lustre{0.f, 0.f, 0.f};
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
					lustre = (S.albedo * 0.5f + V3{0.5f, 0.5f, 0.5f}) * (S.lustre * D * Vn);
				}
				// return (kd + F * spec + lustre) * nl; (28/12/2026) avant la conservation de l'energie ; garde sous
				// NK_ENERGIE_AVANT=1
				if (EnergyBefore())
					return (kd + F * spec + lustre) * nl;
				const float32 muO = Min(nv, 1.f), muI = Min(nl, 1.f);
				const float32 eO = EnergyE(muO, S.rug), eI = EnergyE(muI, S.rug),
							  eAvg = EnergyAvg(kNkEnergyEavg, S.rug);
				// (c) la diffusion multiple : la reflectance moyenne de Schlick, F0 + (1 - F0) / 21
				const V3 fAvg = f0 + (V3{1.f, 1.f, 1.f} - f0) * (1.f / 21.f);
				const float32 lobe = (1.f - eO) * (1.f - eI) / (kPi * Max(1e-4f, 1.f - eAvg));
				const V3 ms = V3{EnergyFms(fAvg.x, eAvg), EnergyFms(fAvg.y, eAvg), EnergyFms(fAvg.z, eAvg)} * lobe;
				// (b) le diffus couple
				const float32 dO = EnergyDielectric(muO, S.rug), dI = EnergyDielectric(muI, S.rug);
				const float32 couple = (1.f - dO) * (1.f - dI) / Max(1e-4f, 1.f - EnergyDielectricAvg(S.rug));
				const V3 kdCouple = S.albedo * ((1.f - S.metal) * invPi * couple);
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

			// (10/11/2026) l'albedo directionnel du vernis (dielectrique n = 1,5, F0 = 0,04), vu sous nv : ce
			// que la couche renvoie, et donc ce qu'elle retire a la base (Cycles : la base x (1 - albedo du
			// vernis vu), mesure le 10/11 : le reflet large d'une base noire sous un vernis garde 94 %)
			inline float32 AlbedoVernis(float32 nv) {
				const float32 k = 1.f - (nv < 0.f ? 0.f : (nv > 1.f ? 1.f : nv));
				return 0.04f + 0.96f * k * k * k * k * k;
			}

			// BSDF opaque : valeur f x cos(wi) -- la base (normale de paillette), puis le vernis (normale lisse)
			V3 EvalBsdf(const Scene &g, const Surface &S, V3 wo, V3 wi) {
				// (11/11/2026) LA FEUILLE MINCE : de l'autre cote, un Lambert x translucide (la lumiere qui
				// traverse la feuille) ; de ce cote-ci, la surface comme avant. Sans translucide : rien ne change.
				if (S.trans > 0.f && Dot(S.ng, wi) < 0.f)
					return S.albedo * (S.trans * Max(0.f, -Dot(S.ns, wi)) / kPi);
				if (S.vernis <= 0.f)
					return EvalBase(g, S, S.nb, wo, wi);
				const float32 nl = Dot(S.ns, wi), nv = Dot(S.ns, wo);
				if (nl <= 0.f || nv <= 0.f || Dot(S.ng, wi) <= 0.f)
					return V3{0.f, 0.f, 0.f};
				const V3 base = EvalBase(g, S, S.nb, wo, wi);
				const V3 h = Norm(wo + wi);
				const float32 a2 = (S.vernisRug * S.vernisRug) * (S.vernisRug * S.vernisRug);
				const float32 kh = 1.f - Max(0.f, Dot(wo, h));
				const float32 Fc = 0.04f + 0.96f * kh * kh * kh * kh * kh;
				const float32 sc = DGgx(Max(0.f, Dot(S.ns, h)), a2) * G1(nl, a2) * G1(nv, a2) / (4.f * nl * nv + 1e-8f);
				const float32 att = g.mutationVernis ? 1.f : 1.f - S.vernis * AlbedoVernis(nv);
				const float32 c = S.vernis * Fc * sc * nl;
				return base * att + V3{c, c, c};
			}

			float32 ProbaSpec(const Surface &S) {
				// return S.metal > 0.5f ? 1.f : (S.rug < 0.3f ? 0.4f : 0.15f); (28/12/2026) avant : un metal ne tirait
				// que dans son lobe GGX ; le lobe de compensation (large, en cosinus) recoit la moitie de ce que le GGX
				// perd
				if (EnergyBefore())
					return S.metal > 0.5f ? 1.f : (S.rug < 0.3f ? 0.4f : 0.15f);
				return S.metal > 0.5f ? 1.f - 0.5f * (1.f - EnergyAvg(kNkEnergyEavg, S.rug))
									  : (S.rug < 0.3f ? 0.4f : 0.15f);
			}

			// la part des tirages donnee au lobe du vernis (net : il porte le reflet du ciel)
			inline float32 ProbaVernis(const Surface &S) {
				return S.vernis > 0.f ? Min(0.5f, 0.2f + 0.3f * S.vernis) : 0.f;
			}

			float32 PdfBase(const Surface &S, V3 n, V3 wo, V3 wi) {
				const float32 nl = Dot(n, wi);
				if (nl <= 0.f)
					return 0.f;
				const V3 h = Norm(wo + wi);
				const float32 a2 = (S.rug * S.rug) * (S.rug * S.rug);
				const float32 nh = Max(0.f, Dot(n, h));
				const float32 ps = ProbaSpec(S);
				const float32 pSpec = DGgx(nh, a2) * nh / (4.f * Max(1e-6f, Dot(wo, h)));
				return ps * pSpec + (1.f - ps) * nl / kPi;
			}

			float32 PdfReflet(const Surface &S, V3 wo, V3 wi);

			// (11/11/2026) la feuille mince : une part pT = t / (1 + t) des tirages va au lobe transmis
			inline float32 ProbaTransmis(const Surface &S) {
				return S.trans > 0.f ? S.trans / (1.f + S.trans) : 0.f;
			}

			float32 PdfBsdf(const Surface &S, V3 wo, V3 wi) {
				if (S.trans <= 0.f)
					return PdfReflet(S, wo, wi);
				const float32 pT = ProbaTransmis(S);
				if (Dot(S.ng, wi) < 0.f)
					return pT * Max(0.f, -Dot(S.ns, wi)) / kPi;
				return (1.f - pT) * PdfReflet(S, wo, wi);
			}

			float32 PdfReflet(const Surface &S, V3 wo, V3 wi) {
				const float32 pb = PdfBase(S, S.nb, wo, wi);
				if (S.vernis <= 0.f)
					return pb;
				float32 pc = 0.f;
				if (Dot(S.ns, wi) > 0.f) {
					const V3 h = Norm(wo + wi);
					const float32 a2 = (S.vernisRug * S.vernisRug) * (S.vernisRug * S.vernisRug);
					const float32 nh = Max(0.f, Dot(S.ns, h));
					pc = DGgx(nh, a2) * nh / (4.f * Max(1e-6f, Dot(wo, h)));
				}
				const float32 pv = ProbaVernis(S);
				return (1.f - pv) * pb + pv * pc;
			}

			// un tirage GGX autour de n, de rugosite rug (u1, u2 donnes)
			V3 SampleGgx(V3 n, float32 rug, V3 wo, float32 u1, float32 u2) {
				V3 t, b;
				Base(n, t, b);
				const float32 a2 = (rug * rug) * (rug * rug);
				const float32 ct = Root((1.f - u1) / (1.f + (a2 - 1.f) * u1));
				const float32 st = Root(1.f - ct * ct);
				const float32 ph = 2.f * kPi * u2;
				const V3 h = t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + n * ct;
				return h * (2.f * Dot(wo, h)) - wo;
			}

			V3 SampleBase(const Surface &S, V3 n, V3 wo, Rng &r) {
				V3 t, b;
				Base(n, t, b);
				const float32 u1 = r.F(), u2 = r.F();
				if (r.F() < ProbaSpec(S)) {
					const float32 a2 = (S.rug * S.rug) * (S.rug * S.rug);
					const float32 ct = Root((1.f - u1) / (1.f + (a2 - 1.f) * u1));
					const float32 st = Root(1.f - ct * ct);
					const float32 ph = 2.f * kPi * u2;
					const V3 h = t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + n * ct;
					return h * (2.f * Dot(wo, h)) - wo;
				}
				const float32 rr = Root(u1), ph = 2.f * kPi * u2;
				return Norm(t * (rr * math::NkCos(ph)) + b * (rr * math::NkSin(ph)) + n * Root(1.f - u1));
			}

			V3 SampleBsdf(const Surface &S, V3 wo, Rng &r) {
				// (11/11) la feuille mince : un Lambert de l'autre cote ; sans translucide, AUCUN tirage de
				// plus (les rendus d'avant restent identiques au pixel)
				if (S.trans > 0.f && r.F() < ProbaTransmis(S)) {
					const V3 nd = S.ns * -1.f;
					V3 t, b;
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

			V3 Ciel(const Scene &g, V3 d) {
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
					const V3 a = texel(x0, y0) * (1.f - tx) + texel(x0 + 1, y0) * tx;
					const V3 b = texel(x0, y0 + 1) * (1.f - tx) + texel(x0 + 1, y0 + 1) * tx;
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

			struct Ctx {
					const NkTcSettings *r;
					V3 soleil, soleilE;
					float32 cosSoleil;
					uint64 rays;
					uint64 nonFinis;
					// (10/11) rayon de SONDE : un rayon « secondaire » des le depart -- ni emission vue ni
					// disque solaire (le temps reel les ajoute lui-meme), la lumiere aux impacts comprise
					bool sonde = false;
					// (03/12/2026) l'absorption du milieu ou se trouve le chemin (1/m ; 0 : l'air) : Chemin
					// l'ecrit a chaque traversee d'un dielectrique absorbant, les rayons d'ombre de Directe la lisent
					V3 absPath{0.f, 0.f, 0.f};
			};

			// NEE : soleil + une source (RIS) ; renvoie la contribution (sans le debit)
			V3 Directe(const Scene &g, Ctx &c, const Surface &S, V3 wo, Rng &r) {
				V3 L{0.f, 0.f, 0.f};
				const V3 o = S.p + S.ng * 2e-3f;
				// (11/11) la feuille mince recoit aussi la lumiere par son autre face : le rayon d'ombre part de ce
				// cote-la
				const V3 oDos = S.p - S.ng * 2e-3f;
				const bool mince = S.trans > 0.f;
				if (!c.r->withoutSun && !gBenchDiskOnly && Lum(c.soleilE) > 0.f &&
					(Dot(S.ng, c.soleil) > 0.f || mince)) {
					V3 t, b;
					Base(c.soleil, t, b);
					const float32 ct = 1.f - r.F() * (1.f - c.cosSoleil), st = Root(1.f - ct * ct),
								  ph = 2.f * kPi * r.F();
					const V3 wi = Norm(t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + c.soleil * ct);
					const V3 f = EvalBsdf(g, S, wo, wi);
					if (Lum(f) > 0.f) {
						++c.rays;
						// (03/12/2026) &c.absPath : le rayon d'ombre part du milieu du chemin (l'eau)
						const V3 tr = Transmission(g, (mince && Dot(S.ng, wi) < 0.f) ? oDos : o, wi, 1e6f, &c.absPath);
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
					// (04/12/2026) LA GRILLE DES LAMPES (GrilleDesLampes) : une candidate sur grAlpha est tiree
					// dans la liste de la case du point, les autres selon la puissance ; le poids RIS prend la
					// probabilite du MELANGE (sans biais : la puissance couvre toutes les lampes). Sans grille, al = 0
					// : u = r.F() x puissance, le tirage d'avant au bit pres.
					const int32 gcase = CaseGrille(g, S.p);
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
						const V3 dv = Mk(q.p[0], q.p[1], q.p[2]) - S.p;
						const float32 d2 = Max(Dot(dv, dv), q.radius * q.radius + 1e-4f);
						const V3 wi = dv * (1.f / Root(d2));
						float32 ph = q.intensite * (mince ? Abs(Dot(S.ns, wi)) : Max(0.f, Dot(S.ns, wi))) / d2;
						if (q.type == 1) {
							const float32 ca = -Dot(wi, Mk(q.dir[0], q.dir[1], q.dir[2]));
							ph *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
						}
						float32 p = q.puissance / g.totalPower;
						if (al > 0.f &&
							!g.grilleMutation) // (04/12/2026) la probabilite du melange ; MUTATION : la puissance seule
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
						const V3 pl =
							Mk(q.p[0], q.p[1], q.p[2]) + Mk(rz * math::NkCos(ph2), z, rz * math::NkSin(ph2)) * q.radius;
						const V3 dv = pl - S.p;
						const float32 d2 = Max(Dot(dv, dv), 1e-4f);
						const float32 dl = Root(d2);
						const V3 wi = dv * (1.f / dl);
						float32 I = q.intensite;
						if (q.type == 1) {
							const float32 ca = -Dot(wi, Mk(q.dir[0], q.dir[1], q.dir[2]));
							I *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
						}
						const V3 f = EvalBsdf(g, S, wo, wi);
						if (I > 0.f && Lum(f) > 0.f) {
							++c.rays;
							const V3 tr =
								Transmission(g, (mince && Dot(S.ng, wi) < 0.f) ? oDos : o, wi, dl - 2e-3f, &c.absPath);
							// estimateur RIS : f L / p_chap x (somme / M)
							const V3 cen = Mk(q.p[0], q.p[1], q.p[2]) - S.p;
							const float32 dc2 = Max(Dot(cen, cen), q.radius * q.radius + 1e-4f);
							const float32 cn = Dot(S.ns, cen * (1.f / Root(dc2)));
							float32 phy = q.intensite * (mince ? Abs(cn) : Max(0.f, cn)) / dc2;
							if (q.type == 1) {
								const float32 ca = -Dot(cen * (1.f / Root(dc2)), Mk(q.dir[0], q.dir[1], q.dir[2]));
								phy *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
							}
							if (phy > 0.f) {
								const float32 W = (sum / (float32)M) / phy;
								const V3 Li = Mk(q.color[0], q.color[1], q.color[2]) * (I / d2);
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
			V3 MiddleDirect(const Scene &g, Ctx &c, V3 p, V3 d, Rng &r) {
				V3 L{0.f, 0.f, 0.f};
				if (!c.r->withoutSun && Lum(c.soleilE) > 0.f) {
					++c.rays;
					const V3 tr = Transmission(g, p, c.soleil, 1e6f, &c.absPath); // (03/12/2026)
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
					const V3 dv = Mk(q.p[0], q.p[1], q.p[2]) - p;
					const float32 d2 = Max(Dot(dv, dv), q.radius * q.radius + 1e-4f);
					const float32 dl = Root(d2);
					const V3 wi = dv * (1.f / dl);
					float32 I = q.intensite;
					if (q.type == 1) {
						const float32 ca = -Dot(wi, Mk(q.dir[0], q.dir[1], q.dir[2]));
						I *= Max(0.f, Min(1.f, (ca - q.cosExt) / Max(1e-3f, (1.f - q.cosExt) * 0.15f)));
					}
					if (I > 0.f && pr > 0.f) {
						++c.rays;
						const V3 tr = Transmission(g, p, wi, dl - 2e-3f, &c.absPath); // (03/12/2026)
						L = L + Mul(Mk(q.color[0], q.color[1], q.color[2]), tr) *
									(I / d2 * PhaseHG(Dot(d, wi), GMiddle()) / pr);
					}
				}
				return L;
			}

			// une direction tiree selon la phase de Henyey-Greenstein autour de la propagation `d`
			V3 SampleHG(V3 d, float32 gg, Rng &r) {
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
				const V3 a = Abs(d.x) > 0.9f ? Mk(0.f, 1.f, 0.f) : Mk(1.f, 0.f, 0.f);
				const V3 t = Norm(Cross(a, d));
				const V3 b = Cross(d, t);
				return Norm(t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + d * ct);
			}

			// (13/11) `aDir` : la part DIRECTE du chemin (tout ce qui est compte jusqu'a la lumiere directe du premier
			// impact non speculaire compris : emission vue, ciel vu par une vitre, soleil et sources sur ce point) ; le
			// reste est l'INDIRECT -- le debruiteur les filtre a part (Debruiter2). Le meme partage que le nuanceur.
			V3 Path(const Scene &g, Ctx &c, V3 o, V3 d, Rng &r, V3 &aAlb, V3 &aNrm, float32 &aZ, V3 *aDir = nullptr) {
				V3 L{0.f, 0.f, 0.f}, beta{1.f, 1.f, 1.f};
				bool speculaire = !c.sonde, aov = false, dirTaken = false;
				const int32 maxRebonds = c.r->unRebond ? 1 : c.r->rebonds;
				// (03/12/2026) LE MILIEU ABSORBANT du chemin : l'air au depart (la camera, une sonde) ; un
				// dielectrique absorbant traverse en entrant le pose, en sortant l'enleve (Ctx::absPath, lu par les
				// rayons d'ombre). Sans matiere absorbante, `insideAbs` reste faux : aucun calcul de plus, l'image
				// d'avant au bit pres.
				c.absPath = V3{0.f, 0.f, 0.f};
				bool insideAbs = false;
				for (int32 rebond = 0; rebond <= maxRebonds; ++rebond) {
					Impact h;
					++c.rays;
					const bool hit = Tracer(g, o, d, 1e6f, h);
					// (13/11) LE MILIEU PARTICIPANT : un vol libre tire dans la boite (-ln(u) / sigma) ; s'il finit
					// avant la surface (ou le ciel), le chemin DIFFUSE dans le milieu : poids x albedo, lumiere directe
					// au point, nouvelle direction selon la phase. Sinon il passe (la transmittance est la probabilite
					// du passage).
					if (gMiddle.active && !c.sonde) {
						float32 t0, t1;
						if (MiddleInterval(o, d, hit ? h.t : 1e30f, t0, t1)) {
							const float32 ts =
								t0 - (float32)math::NkLog((float64)Max(1e-7f, 1.f - r.F())) / gMiddle.sigma;
							if (ts < t1) {
								const V3 p = o + d * ts;
								beta = beta * gMiddle.albedo;
								if (insideAbs) // (03/12/2026) le trajet absorbant jusqu'a la diffusion
									beta = Mul(beta, Absorbee(c.absPath, ts));
								if (!aov) {
									aAlb = V3{1.f, 1.f, 1.f};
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
						if ((speculaire || gBenchDiskOnly) && !c.sonde && !c.r->withoutSun &&
							Dot(d, c.soleil) >= c.cosSoleil)
							L = L + Mul(beta, c.soleilE * (1.f / (2.f * kPi * (1.f - c.cosSoleil))));
						if (!aov) {
							aAlb = V3{1.f, 1.f, 1.f};
							aNrm = d * -1.f;
							aZ = 1e4f;
							aov = true;
						}
						break;
					}
					Surface S;
					Surf(g, h, o, d, c.r->withoutMaps, c.r->withoutClearcoat, c.r->argile, S);
					// (10/11) regularisation apres le premier rebond : un reflet net vu PAR un rebond diffus
					// ne fait que des pics (caustiques) que le debruiteur ne sait pas lisser ; le vernis aussi
					if (c.r->regulariser && rebond > 0 && !S.verre) {
						S.rug = Max(S.rug, 0.3f);
						S.vernisRug = Max(S.vernisRug, 0.3f);
					}
					if (speculaire && !c.sonde && Lum(S.emis) > 0.f) {
						V3 e = Mul(beta, S.emis);
						if (c.r->regulariser && rebond > 0) {
							const float32 l = Lum(e);
							if (l > c.r->ecretage)
								e = e * (c.r->ecretage / l);
						}
						L = L + e;
					}
					if (S.verre) {
						// dielectrique lisse n = 1,5 : Fresnel exact, reflexion ou refraction
						const bool entre = Dot(d, S.ng) < 0.f;
						const V3 n = entre ? S.ng : S.ng * -1.f;
						// (02/12/2026) l'indice de la matiere quand elle en porte un (l'eau : 1,333) ;
						// sinon le verre, 1,5, les memes constantes qu'avant. (v d'avant, gardee : toujours 1,5.)
						float32 eta = entre ? 1.f / 1.5f : 1.5f;
						if (S.indice > 0.5f)
							eta = entre ? 1.f / S.indice : S.indice;
						const float32 ci = -Dot(d, n);
						const float32 s2 = eta * eta * (1.f - ci * ci);
						float32 F = 1.f;
						V3 dt{0.f, 0.f, 0.f};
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
								c.absPath = within ? S.absorption : V3{0.f, 0.f, 0.f};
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
					const V3 wo = d * -1.f;
					V3 Ld = Directe(g, c, S, wo, r);
					if (rebond > 0) {
						const float32 l = Lum(Mul(beta, Ld));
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
					const V3 wi = SampleBsdf(S, wo, r);
					const float32 pdf = PdfBsdf(S, wo, wi);
					if (pdf <= 1e-8f)
						break;
					const V3 f = EvalBsdf(g, S, wo, wi);
					if (Lum(f) <= 0.f)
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

			// (17/11/2026) LA SORTIE EN MEMOIRE (NkTcFinaliserSommesRGBA) : un chemin nul ecrit ici (L x H x 4, haut en
			// bas)
			uint8 *gRgbaOutput = nullptr;

			// (24/11/2026, film-final-maison) LA TABLE DU sRGB : Srgb8 cherche une puissance (NkPow, en double) par
			// canal, 6,2 millions par image 1920x1080 ; Aces rend [0, 1] : une table de 65 536 pas (le pas 1/65535
			// deplace le code de 0,05 au plus : un code sur 255 au plus, aux frontieres d'arrondi). EN OPTION
			// (NK_TRACEUR_SRGB_TABLE=1, le film) : sans elle, le calcul d'avant, au code pres, pour tous les autres
			// bancs.
			struct TableSrgb {
					uint8 v[65536];

					TableSrgb() {
						for (int32 i = 0; i < 65536; ++i)
							v[i] = Srgb8((float32)i / 65535.f);
					}
			};

			inline uint8 Srgb8Table(float32 c) {
				static const TableSrgb t; // (initialisation garantie une fois, meme a plusieurs fils)
				if (!(c >= 0.f))		  // (NaN compris)
					c = 0.f;
				if (c > 1.f)
					c = 1.f;
				return t.v[(int32)(c * 65535.f + 0.5f)];
			}

			inline uint8 Srgb8Written(float32 c) {
				static const char *sTable = env::GetEnvVar("NK_TRACEUR_SRGB_TABLE");
				static const bool table = sTable && sTable[0] == '1';
				return table ? Srgb8Table(c) : Srgb8(c);
			}

			// (02/12/2026) `etalonner` : L'ETALONNAGE DES COULEURS du traceur final (NkColorGrading.h,
			// NkTracerGradingSet) : la table posee par l'application, lue apres l'ACES, avant l'encodage sRGB, sur
			// l'image finale seulement (jamais l'image brute). Aucune table posee (le defaut) : les memes calculs, au
			// bit.
			bool WritePng(const char *path, const NkVector<float32> &rgb, int32 L, int32 H, float32 expo,
						  bool etalonner = false) {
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

			// (24/11/2026, film-final-maison) LA FIN D'IMAGE EN TACHE DE FOND (NK_TRACEUR_ECRITURE_FOND=1, le film
			// trace) : la finition (bloom, vignette, etalonnage), la conversion sRGB et le PNG de l'image se font sur
			// UN fil a part pendant que la carte calcule l'image suivante ; une seule fin en cours (la suivante attend
			// la precedente) ; NkTcWaitWrites() a la fin de la liste (NkRenduRealiste) et a chaque oubli d'historique.
			// Sans la variable : le chemin d'avant, dans le fil du rendu.
			struct BackgroundEnd {
					threading::NkThread fil;
					bool active = false;
					bool ok = true;
					char path[600] = {0};
					NkVector<float32> rgb;
					int32 L = 0, H = 0;
					float32 expo = 1.f, tanHalfV = 1.f;
					bool finition = false;
					NkFinish end;
			};

			BackgroundEnd &FF() {
				static BackgroundEnd f;
				return f;
			}

			bool BackgroundEndRequested() {
				static const char *s = env::GetEnvVar("NK_TRACEUR_ECRITURE_FOND");
				return s && s[0] == '1';
			}

			void FinishBackgroundEnd() {
				BackgroundEnd &f = FF();
				if (!f.active)
					return;
				f.fil.Join();
				f.active = false;
				if (!f.ok)
					NkPrintfOutput("[traceur] FIN D'IMAGE EN FOND : ECRITURE REFUSEE pour %s\n", f.path);
			}

			// rgb : l'image debruitee, AVANT l'exposition ; la tache l'expose, la finit et l'ecrit
			bool LaunchBackgroundEnd(const char *png, const NkVector<float32> &rgb, int32 L, int32 H, float32 expo,
									 const NkFinish &end, float32 tanHalfV) {
				FinishBackgroundEnd();
				BackgroundEnd &f = FF();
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
				f.fil = threading::NkThread([](void *) {
					BackgroundEnd &x = FF();
					if (x.finition) {
						const usize nn = (usize)x.L * (usize)x.H * 3u;
						for (usize i = 0; i < nn; ++i)
							x.rgb[i] *= x.expo;
						NkFinitionAppliquer(x.end, x.rgb.Data(), x.L, x.H, x.tanHalfV);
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
						   bool rejeter = false) {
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
						const float32 a = Max(Lum(Mk(A[i * 3], A[i * 3 + 1], A[i * 3 + 2])), floorValue);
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
										m += Lum(Mk(il2[q * 3], il2[q * 3 + 1], il2[q * 3 + 2]));
									}
							m *= 1.f / 8.f;
							const float32 lp = Lum(Mk(il2[p * 3], il2[p * 3 + 1], il2[p * 3 + 2]));
							const float32 plafond = 4.f * m + 1e-4f;
							// (10/11) une luciole est un pic NON CONVERGE (quelques echantillons sur des
							// centaines : erreur relative de la moyenne ~ 1) ; l'eclat d'une PAILLETTE au soleil
							// est un pic converge (une part stable des echantillons le voit : erreur < 0,3) --
							// on le garde. `var` : la variance de la moyenne (luminance brute).
							const float32 lb = Lum(Mk(rgb[p * 3], rgb[p * 3 + 1], rgb[p * 3 + 2]));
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
							const V3 cp = Mk(il[p * 3], il[p * 3 + 1], il[p * 3 + 2]);
							const float32 lp = Lum(cp);
							const V3 np = Mk(nrm[p * 3], nrm[p * 3 + 1], nrm[p * 3 + 2]);
							const float32 zp = z[p];
							const float32 sl = 4.f * Root(Max(va[p], 0.f)) + 1e-4f;
							V3 s{0.f, 0.f, 0.f};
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
									const V3 cq = Mk(il[q * 3], il[q * 3 + 1], il[q * 3 + 2]);
									const V3 nq = Mk(nrm[q * 3], nrm[q * 3 + 1], nrm[q * 3 + 2]);
									const float32 dn = Max(0.f, Dot(np, nq));
									float32 wn = dn * dn;
									wn = wn * wn;
									wn = wn * wn;
									wn = wn * wn; // dn^16
									const float32 wz =
										math::NkExp(-Abs(zp - z[q]) / Max(1e-3f, 0.03f * zp * (float32)pas));
									const float32 wl = math::NkExp(-Abs(lp - Lum(cq)) / sl);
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
								int32 variancePasses = 1, float32 planeTolerance = 0.f) {
				const usize n = (usize)L * (usize)H;
				NkVector<float32> c2, v2, vf, vt;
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
					auto line = [&](nk_size yy) {
						const int32 y = (int32)yy;
						for (int32 x = 0; x < L; ++x) {
							const usize p = (usize)y * (usize)L + (usize)x;
							const V3 cp = Mk(c[p * 3], c[p * 3 + 1], c[p * 3 + 2]);
							const float32 lp = Lum(cp);
							const V3 np = Mk(nrm[p * 3], nrm[p * 3 + 1], nrm[p * 3 + 2]);
							const float32 zp = z[p];
							const float32 sl = sigmaL * Root(Max(vf[p], 0.f)) + 1e-4f;
							V3 s{0.f, 0.f, 0.f};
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
									const V3 cq = Mk(c[q * 3], c[q * 3 + 1], c[q * 3 + 2]);
									const V3 nq = Mk(nrm[q * 3], nrm[q * 3 + 1], nrm[q * 3 + 2]);
									const float32 dn = Max(0.f, Dot(np, nq));
									float32 wn = dn * dn;
									wn = wn * wn;
									wn = wn * wn;
									wn = wn * wn;
									wn = wn * wn; // dn^32
									const float32 wz =
										math::NkExp(-Abs(zp - z[q]) / Max(1e-3f, 0.03f * zp * (float32)pas));
									const float32 wl = math::NkExp(-Abs(lp - Lum(cq)) / sl);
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

			// (13/11/2026) LE DEBRUITEUR 2 (Rodolf, 13/11 : « le denoising doit etre plus efficace, il laisse des
			// taches visibles »). Les taches sont du bruit BASSE FREQUENCE : l'indirect sous-echantillonne etale en
			// plaques.
			//  - DIRECT et INDIRECT filtres A PART, chacun DEMODULE par l'albedo (le detail des textures ne passe pas
			//    dans le filtre : il revient a la remodulation) ;
			//  - les LUCIOLES de l'indirect ecretees AVANT le filtre (pic non converge plus de 4 fois la moyenne de ses
			//    voisins) -- sinon le filtre les etale en plaques ;
			//  - l'indirect : 5 iterations (pas 1 a 16 : noyau large) ; le direct : 2 iterations (les ombres du soleil
			//    restent nettes) ; variance prefiltree (AtrousVariance).
			// L'ancien (Debruiter) reste : NkTcSettings.debruiteur = 1, la contre-epreuve du banc.
			// (28/12/2026) les reglages de l'indirect, nommes (5 et 4 : les valeurs du 13/11, en dur jusqu'ici)
			constexpr int32 kDenoiseIndirectIterations = 5;
			constexpr float32 kDenoiseIndirectSigma = 4.f;
			constexpr int32 kDenoiseIndirectVariancePasses = 1;		// passes de la gaussienne 3 x 3 sur la variance
			constexpr float32 kDenoiseIndirectPlaneTolerance = 0.f; // poids de plan (relatif) ; 0 = coupe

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
					const float32 la = Max(Lum(Mk(alb[i * 3], alb[i * 3 + 1], alb[i * 3 + 2])), pl);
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
									m += Lum(Mk(cI0[q * 3], cI0[q * 3 + 1], cI0[q * 3 + 2]));
								}
						m *= 1.f / 8.f;
						const float32 lp = Lum(Mk(cI0[p * 3], cI0[p * 3 + 1], cI0[p * 3 + 2]));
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
				AtrousVariance(cI, vI, nrm, z, L, H, iterIndirect, sigmaIndirect, variancePasses, planeTolerance);
				AtrousVariance(cD, vD, nrm, z, L, H, 2, 4.f);
				for (usize i = 0; i < n; ++i)
					for (int32 k = 0; k < 3; ++k)
						rgb[i * 3 + (usize)k] =
							(cD[i * 3 + (usize)k] + cI[i * 3 + (usize)k]) * Max(alb[i * 3 + (usize)k], pl);
			}

			// Rendu dans des tampons (sert au banc et a NkTcRendre)
			struct Buffers {
					NkVector<float32> sum, alb, nrm, z, lum2;
					int32 spp = 0;
					// (13/11) la part DIRECTE (somme), le carre de la luminance INDIRECTE (somme) et le nombre
					// d'echantillons DE CHAQUE PIXEL (l'echantillonnage adaptatif en donne moins aux pixels convergés)
					NkVector<float32> dir, li2, nb;
					// (18/12/2026) LE GRAIN PAR PAQUETS (NkTcSettings.adaptPaquet) : l'etat de chaque
					// pixel et le masque des pixels actifs ; vides sans lui (le chemin d'avant)
					NkVector<NkAdPixel> paquets;
					NkVector<uint8> active;
			};

			// (13/11) UN PIXEL CONVERGE : au moins `adaptMin` echantillons, et l'erreur type de sa moyenne (luminance)
			// sous `adaptSeuil` fois sa luminance -- un plancher `adaptFloor` (une fraction de la luminance moyenne
			// de l'image, posee apres les premieres passes) pour que le noir ne reclame pas d'echantillons sans fin
			bool PixelConverge(const float32 *sum3, float32 lum2, float32 nb, const NkTcSettings &r) {
				if (nb < (float32)r.adaptMin || nb <= 0.f)
					return false;
				const float32 m = Lum(Mk(sum3[0], sum3[1], sum3[2])) / nb;
				const float32 v = Max(0.f, lum2 / nb - m * m) / nb;
				return Root(v) <= r.adaptThreshold * Max(m, r.adaptFloor);
			}

			void Passe(const Scene &g, const NkTcCamera &cam, const NkTcSettings &r, Buffers &tb, int32 sppPasse,
					   int32 seed, uint64 &rays) {
				const int32 L = cam.L, H = cam.H;
				const V3 oeil = Mk(cam.oeil[0], cam.oeil[1], cam.oeil[2]);
				const V3 fw = Norm(Mk(cam.target[0], cam.target[1], cam.target[2]) - oeil);
				const V3 rt = Norm(Cross(fw, V3{0.f, 1.f, 0.f}));
				const V3 up = Cross(rt, fw);
				const float32 th = 18.f / Max(1.f, cam.focaleMM); // tan du demi-angle vertical
				const float32 asp = (float32)L / (float32)H;
				// (13/11) LA PROFONDEUR DE CHAMP : lentille mince de rayon focale / (2 N), plan net a `mise` le long de
				// l'axe ; 0 : le stenope d'avant (aucun tirage aleatoire en plus : l'image d'avant au pixel)
				const float32 lensRadius = cam.ouverture > 0.f ? (cam.focaleMM * 1e-3f) / (2.f * cam.ouverture) : 0.f;
				const V3 towardTarget = Mk(cam.target[0], cam.target[1], cam.target[2]) - oeil;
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
					Ctx c;
					c.r = &r;
					c.soleil = Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]);
					c.soleilE = Mk(g.s.sunColor[0], g.s.sunColor[1], g.s.sunColor[2]) * g.s.soleilE;
					c.cosSoleil = g.s.sunCosHalfAngle; // (03/12/2026) le type de ciel ; avant 0.99998918f // demi-angle
													   // 0,2665 deg
					c.rays = 0;
					c.nonFinis = 0;
					tNoeuds = 0;
					tTris = 0;
					const bool paquets = tb.active.Size() == (usize)L * (usize)H; // (18/12) le grain par paquets
					for (int32 x = 0; x < L; ++x) {
						const usize p = (usize)y * (usize)L + (usize)x;
						// (13/11) L'ECHANTILLONNAGE ADAPTATIF : un pixel CONVERGE ne recoit plus d'echantillons (le
						// meme critere que le nuanceur : PixelConverge)
						// (18/12/2026) PAR PAQUETS : le masque pose ENTRE deux paquets (NkAdMask,
						// NkZonesReglage.h) decide ; sans lui, le critere par echantillon d'avant
						if (paquets ? tb.active[p] == 0
									: (r.adaptThreshold > 0.f &&
									   PixelConverge(tb.sum.Data() + p * 3, tb.lum2[p], tb.nb[p], r)))
							continue;
						Rng rng{Blend(((uint64)p << 20) ^ ((uint64)seed * 0x9E3779B97F4A7C15ULL) ^ 0x1234567ULL)};
						float32 lumPaquet =
							0.f; // (18/12) la somme des luminances du paquet (lue en mode paquets seulement)
						for (int32 sm = 0; sm < sppPasse; ++sm) {
							const float32 px = ((float32)x + rng.F()) / (float32)L * 2.f - 1.f;
							const float32 py = 1.f - ((float32)y + rng.F()) / (float32)H * 2.f;
							V3 d = Norm(fw + rt * (px * th * asp) + up * (py * th));
							V3 o = oeil;
							if (lensRadius > 0.f) {
								// le point net du rayon central, puis un point de la lentille (disque concentrique,
								// Shirley et Chiu 1997 : pas de tassement au centre) ; le meme calcul que le nuanceur
								const V3 pf = oeil + d * (mise / Dot(d, fw));
								const float32 ua = 2.f * rng.F() - 1.f, ub = 2.f * rng.F() - 1.f;
								float32 lr = 0.f, lphi = 0.f;
								if (Abs(ua) > Abs(ub)) {
									lr = ua;
									lphi = 0.78539816f * (ub / ua);
								} else if (ub != 0.f) {
									lr = ub;
									lphi = 1.57079633f - 0.78539816f * (ua / ub);
								}
								o = oeil + rt * (lr * math::NkCos(lphi) * lensRadius) +
									up * (lr * math::NkSin(lphi) * lensRadius);
								d = Norm(pf - o);
							}
							V3 a{1.f, 1.f, 1.f}, nn{0.f, 1.f, 0.f}, dirc{0.f, 0.f, 0.f};
							float32 zz = 1e4f;
							V3 Lc = Path(g, c, o, d, rng, a, nn, zz, &dirc);
							// un echantillon non fini (NaN, infini) est ecarte et compte : sinon il noircit
							// le pixel apres le rendu des tons (points noirs lus sur `tc1`)
							if (!(Lc.x == Lc.x && Lc.y == Lc.y && Lc.z == Lc.z) || Lc.x > 1e20f || Lc.y > 1e20f ||
								Lc.z > 1e20f) {
								Lc = V3{0.f, 0.f, 0.f};
								dirc = V3{0.f, 0.f, 0.f};
								++c.nonFinis;
							}
							if (!(dirc.x == dirc.x && dirc.y == dirc.y && dirc.z == dirc.z))
								dirc = V3{0.f, 0.f, 0.f};
							// (13/11) LES LUCIOLES : la part indirecte de l'echantillon ecretee a `ecretage` (le ciel
							// vu apres un rebond y echappait) -- comme le nuanceur
							if (r.regulariser) {
								const V3 ci = Lc - dirc;
								const float32 li0 = Lum(ci);
								if (li0 > r.ecretage)
									Lc = dirc + ci * (r.ecretage / li0);
							}
							// (13/11) le direct, le carre de la luminance indirecte, le nombre d'echantillons du pixel
							tb.dir[p * 3] += dirc.x;
							tb.dir[p * 3 + 1] += dirc.y;
							tb.dir[p * 3 + 2] += dirc.z;
							{
								const float32 li = Lum(Lc) - Lum(dirc);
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
							const float32 l = Lum(Lc);
							tb.lum2[p] += l * l;
							lumPaquet += l;
						}
						if (paquets)
							NkAdAddPacket(tb.paquets[p], lumPaquet, sppPasse);
					}
					rl[(usize)y] = c.rays;
					rn[(usize)y] = c.nonFinis;
					rno[(usize)y] = tNoeuds;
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
					gNoeuds += rno[i];
					gTriangles += rtr[i];
				}
				tb.spp += sppPasse;
			}

			void InitTampons(Buffers &tb, int32 L, int32 H) {
				const usize n = (usize)L * (usize)H;
				tb.sum.Resize(n * 3);
				tb.alb.Resize(n * 3);
				tb.nrm.Resize(n * 3);
				tb.z.Resize(n);
				tb.lum2.Resize(n);
				for (usize i = 0; i < n * 3; ++i) {
					tb.sum[i] = 0.f;
					tb.alb[i] = 0.f;
					tb.nrm[i] = 0.f;
				}
				for (usize i = 0; i < n; ++i) {
					tb.z[i] = 0.f;
					tb.lum2[i] = 0.f;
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
			void Moyennes(const Buffers &tb, int32 L, int32 H, NkVector<float32> &rgb, NkVector<float32> &alb,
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
						const float32 mi = Lum(Mk(rgb[i * 3] - dir[i * 3], rgb[i * 3 + 1] - dir[i * 3 + 1],
												  rgb[i * 3 + 2] - dir[i * 3 + 2]));
						varI[i] = tb.li2.Size() == n ? Max(0.f, tb.li2[i] * inv - mi * mi) * inv : 0.f;
					}
					const V3 nn = Norm(Mk(tb.nrm[i * 3], tb.nrm[i * 3 + 1], tb.nrm[i * 3 + 2]));
					nrm[i * 3] = nn.x;
					nrm[i * 3 + 1] = nn.y;
					nrm[i * 3 + 2] = nn.z;
					z[i] = tb.z[i] * inv;
					const float32 m = Lum(Mk(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2]));
					var[i] = Max(0.f, tb.lum2[i] * inv - m * m) * inv;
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
				static const char *sBanc = env::GetEnvVar("NK_TRACEUR_MOYENNES_BANC");
				static bool benchDone = false;
				if (sBanc && sBanc[0] == '1' && !benchDone) {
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

			// =====================================================================
			//  (17/11/2026) LE DEBRUITAGE TEMPOREL D'UNE SUITE D'IMAGES
			// =====================================================================
			// Le film clignotait : chaque image avait son bruit, debruite seul. La camera bouge, la scene glisse sous
			// un motif de bruit colle a l'ecran (la graine est celle du pixel) et les taches du debruiteur se deforment
			// d'une image a l'autre (mesure du 17/11, sejour en mouvement : 5,7 % des pixels plats changent de plus de
			// 4 niveaux d'une image a l'autre au-dela du mouvement). La scene est IMMOBILE : le point vu par un pixel
			// de l'image t l'etait a l'image t-1, ailleurs dans l'image. On le retrouve (profondeur du premier impact,
			// camera precedente, quatre pixels voisins) et ses SOMMES s'ajoutent, ponderees, a celles du pixel : la
			// meme moyenne, plus d'echantillons, un bruit attache au monde et plus a l'ecran.
			struct CameraFrame {
					V3 oeil{0.f, 0.f, 0.f}, fw{0.f, 0.f, -1.f}, rt{1.f, 0.f, 0.f}, up{0.f, 1.f, 0.f};
					float32 th = 1.f, asp = 1.f;
					int32 L = 0, H = 0;
			};

			// le repere de Passe (le meme rayon que le nuanceur), au centre du pixel
			CameraFrame Repere(const NkTcCamera &cam) {
				CameraFrame c;
				c.oeil = Mk(cam.oeil[0], cam.oeil[1], cam.oeil[2]);
				c.fw = Norm(Mk(cam.target[0], cam.target[1], cam.target[2]) - c.oeil);
				c.rt = Norm(Cross(c.fw, V3{0.f, 1.f, 0.f}));
				c.up = Cross(c.rt, c.fw);
				c.th = 18.f / Max(1.f, cam.focaleMM);
				c.L = cam.L;
				c.H = cam.H;
				c.asp = (float32)cam.L / (float32)(cam.H > 0 ? cam.H : 1);
				return c;
			}

			inline V3 PixelRadius(const CameraFrame &c, float32 x, float32 y) {
				const float32 px = (x + 0.5f) / (float32)c.L * 2.f - 1.f;
				const float32 py = 1.f - (y + 0.5f) / (float32)c.H * 2.f;
				return Norm(c.fw + c.rt * (px * c.th * c.asp) + c.up * (py * c.th));
			}

			struct History {
					bool valid = false;
					NkTcCamera cam;
					Buffers tb;
					int32 images = 0; ///< images melangees depuis la derniere chute
			};

			History &Hist() {
				static History h;
				return h;
			}

			constexpr float32 kZCiel = 1e3f;  // au-dela : le ciel (aZ = 1e4 dans le nuanceur) -- sans historique
			constexpr float32 kHistMax = 8.f; // l'historique compte au plus 8 fois les echantillons de l'image
			constexpr int32 kChannels = 15;	  // somme 3, albedo 3, normale 3, direct 3, lum2, li2, nb (z a part)

			inline void ReadChannels(const Buffers &tb, usize q, float32 *c) {
				for (int32 k = 0; k < 3; ++k) {
					c[k] = tb.sum[q * 3 + (usize)k];
					c[3 + k] = tb.alb[q * 3 + (usize)k];
					c[6 + k] = tb.nrm[q * 3 + (usize)k];
					c[9 + k] = tb.dir[q * 3 + (usize)k];
				}
				c[12] = tb.lum2[q];
				c[13] = tb.li2[q];
				c[14] = tb.nb[q];
			}

			inline void AddChannels(Buffers &tb, usize i, const float32 *c, float32 a) {
				for (int32 k = 0; k < 3; ++k) {
					tb.sum[i * 3 + (usize)k] += a * c[k];
					tb.alb[i * 3 + (usize)k] += a * c[3 + k];
					tb.nrm[i * 3 + (usize)k] += a * c[6 + k];
					tb.dir[i * 3 + (usize)k] += a * c[9 + k];
				}
				tb.lum2[i] += a * c[12];
				tb.li2[i] += a * c[13];
				tb.nb[i] += a * c[14];
			}

			struct TemporalSummary {
					float32 shareWith = 0.f; ///< part des pixels (hors ciel) qui recoivent un historique
					float32 gain = 0.f; ///< echantillons d'historique / echantillons de l'image, en moyenne sur eux
			};

			// `cour` (les sommes de l'image, camera `cam`) recoit l'historique `h` (camera `camH`), au poids `poids`.
			// `mutation` : la contre-epreuve du banc (le meme pixel, sans reprojection).
			TemporalSummary BlendHistory(const NkTcCamera &cam, const Buffers &h, const NkTcCamera &camH,
										 float32 weights, bool mutation, Buffers &cour) {
				TemporalSummary b;
				const CameraFrame c = Repere(cam), p = Repere(camH);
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
						const V3 X = c.oeil + PixelRadius(c, (float32)x, (float32)y) * zc;
						const V3 nc = Norm(Mk(cour.nrm[i * 3], cour.nrm[i * 3 + 1], cour.nrm[i * 3 + 2]));
						const V3 v = X - p.oeil;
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
								const V3 Xq = p.oeil + PixelRadius(p, (float32)tx, (float32)ty) * zq;
								if (Abs(Dot(Xq - X, nc)) > 0.01f * dist + 0.01f)
									continue;
								const V3 nq = Norm(Mk(h.nrm[q * 3], h.nrm[q * 3 + 1], h.nrm[q * 3 + 2]));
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
						const float32 lc = Lum(Mk(cour.sum[i * 3], cour.sum[i * 3 + 1], cour.sum[i * 3 + 2])) / nbc;
						const float32 lh = Lum(Mk(acc[0], acc[1], acc[2])) / nbh;
						float32 sc = Root(Max(0.f, cour.lum2[i] / nbc - lc * lc) / nbc);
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
							const float32 vc = Max(0.f, cour.lum2[i] / nbc - lc * lc);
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
				const CameraFrame ra = Repere(a), rb = Repere(b);
				const V3 d = ra.oeil - rb.oeil;
				return Dot(d, d) > 0.25f || Dot(ra.fw, rb.fw) < 0.985f ||
					   Abs(a.focaleMM - b.focaleMM) > 0.05f * Max(1.f, a.focaleMM);
			}

			// L'historique pour la vue `cam` : vrai si `sortie` (l'image + l'historique reprojete) remplace l'image.
			// Sans `temporel`, l'historique tombe (une suite reprise plus tard ne melange pas une vieille image).
			bool Temporel(const NkTcCamera &cam, const NkTcSettings &r, const Buffers &image, Buffers &output) {
				History &h = Hist();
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
					const TemporalSummary b = BlendHistory(cam, h.tb, h.cam, Min(r.temporel, 0.98f), mutation, output);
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

			// (14/12, la fenetre) NK_TRACEUR_TEMPOREL_APRES_FENETRE=<K> (2 a 16) : au lieu de la moyenne glissante, la
			// moyenne des K dernieres images debruitees, CHACUNE reprojetee UNE fois depuis sa propre camera. La
			// moyenne glissante reprojette sa propre sortie a chaque image : l'interpolation bilineaire s'y empile (un
			// flou qui grandit, ~0,8 px a 0,8) ; ici chaque image ancienne n'est interpolee qu'une fois, le flou ne
			// s'accumule pas.
			constexpr int32 kFenetreMax = 16;

			struct HistoryAfter {
					bool valid = false;
					NkTcCamera cam;
					NkVector<float32> rgb, z, nrm;
					int32 images = 0;
					// la fenetre : les images debruitees d'avant (pas les sorties), la plus recente en [0]
					NkTcCamera camF[kFenetreMax];
					NkVector<float32> rgbF[kFenetreMax], zF[kFenetreMax], nrmF[kFenetreMax];
					int32 nF = 0;
			};

			HistoryAfter &HistAfter() {
				static HistoryAfter h;
				return h;
			}

			// la valeur de l'image ancienne (hr, hz, hn ; camera p) au point X (normale nc) vu par le pixel (x, y) de
			// la camera c, en bilineaire sur les quatre voisins qui voient le MEME point (memes tests que BlendHistory)
			// ; faux si moins d'un quart du poids. `mutation` : le meme pixel, sans reprojection (la contre-epreuve).
			bool SamplePrevious(const CameraFrame &p, int32 x, int32 y, const V3 &X, const V3 &nc,
								const NkVector<float32> &hr, const NkVector<float32> &hz, const NkVector<float32> &hn,
								bool mutation, V3 &hv) {
				const int32 L = p.L, H = p.H;
				const V3 v = X - p.oeil;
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
						const V3 Xq = p.oeil + PixelRadius(p, (float32)tx, (float32)ty) * zq;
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

			// le poids d'une valeur ancienne `hv` contre la valeur de l'image `cv` : 1 dans la tolerance relative, puis
			// tol/ecart
			inline float32 ToleranceWeight(const V3 &cv, const V3 &hv, float32 tol) {
				const float32 lc = Lum(cv), lh = Lum(hv);
				const float32 ec = Abs(lh - lc), t = tol * Max(lc, lh) + 1e-4f;
				return ec > t ? t / ec : 1.f;
			}

			// `rgb` (l'image debruitee, lineaire, camera `cam`, profondeur `z`, normales `nrm` de l'image) recoit
			// l'historique ; rend la part des pixels (hors ciel) qui l'ont recu
			float32 SmoothAfter(const NkTcCamera &cam, float32 weights, NkVector<float32> &rgb,
								const NkVector<float32> &z, const NkVector<float32> &nrm, const NkVector<float32> *alb,
								bool logOnce) {
				HistoryAfter &h = HistAfter();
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
				const bool fenetre = K >= 2;
				const int32 kMax = K < kFenetreMax ? K : kFenetreMax;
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
				if (suffix && (fenetre ? h.nF > 0 : h.rgb.Size() == n * 3)) {
					const CameraFrame c = Repere(cam), p = Repere(h.cam);
					CameraFrame pF[kFenetreMax];
					for (int32 k = 0; k < h.nF; ++k)
						pF[k] = Repere(h.camF[k]);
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
							const V3 X = c.oeil + PixelRadius(c, (float32)x, (float32)y) * zc;
							const V3 nc = Mk(nrm[i * 3], nrm[i * 3 + 1], nrm[i * 3 + 2]);
							const V3 cv = Mk(image[i * 3], image[i * 3 + 1], image[i * 3 + 2]);
							V3 hv{0.f, 0.f, 0.f};
							if (fenetre) {
								// la moyenne de l'image et des anciennes qui voient le meme point, chacune a son poids
								// de tolerance
								V3 s = cv;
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
						if (fenetre)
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
				if (fenetre) {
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

			// (23/11/2026) LA BVH EN CACHE DISQUE (NK_TRACEUR_CACHE_BVH=<dossier>, opt-in). Construire est
			// mono-fil : 39 a 55 s pour la maison (7,3 M triangles), 406 s la machine chargee (la course OpenGL du -16,
			// tuee au delai). La BVH ne depend que des POSITIONS des triangles, dans l'ordre de la scene (et de
			// l'algorithme : kBvhVersion, a changer avec Construire). Le fichier bvh_<empreinte>_<n>.bin du dossier
			// garde `ordre` et `noeuds` tels que Construire les a laisses : relus, la meme BVH au bit pres (la meme
			// image). Relu, il est VERIFIE (en-tete, taille, ordre = une permutation, enfants et feuilles dans les
			// bornes) ; refuse, la BVH est reconstruite et le fichier reecrit. NK_TRACEUR_CACHE_BVH_MUTATION=1 (la
			// contre-epreuve) : l'ordre relu est abime -- la verification doit le refuser.
			constexpr uint32 kBvhMagique = 0x4856424Eu; // « NBVH »
			constexpr uint32 kBvhVersion = 1u;

			uint64 BvhFingerprint(const Scene &g, usize nt) {
				uint64 h = 1469598103934665603ull ^ ((uint64)kBvhVersion << 32) ^ (uint64)nt;
				for (usize i = 0; i < nt; ++i) {
					const Triangle &t = g.tris[i];
					const float32 f[9] = {t.v0.x, t.v0.y, t.v0.z, t.e1.x, t.e1.y, t.e1.z, t.e2.x, t.e2.y, t.e2.z};
					for (int32 k = 0; k < 9; ++k) {
						uint32 w;
						memory::NkMemCopy(&w, &f[k], sizeof(w));
						h = (h ^ (uint64)w) * 1099511628211ull;
					}
				}
				return h;
			}

			bool BvhCachePath(const Scene &g, usize nt, char *path, usize cap, uint64 *fingerprint) {
				const char *folder = env::GetEnvVar("NK_TRACEUR_CACHE_BVH");
				if (!folder || !folder[0])
					return false;
				*fingerprint = BvhFingerprint(g, nt);
				NkSnprintf(path, cap, "%s/bvh_%016llx_%llu.bin", folder, (unsigned long long)*fingerprint,
						   (unsigned long long)nt);
				return true;
			}

			bool ReadBvhCache(Scene &g, usize nt) {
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
					nn == 0u || o.Size() != head + nt * sizeof(uint32) + nn * sizeof(Node)) {
					NkPrintfOutput("[traceur] BVH : cache REFUSE (en-tete ou taille) -- reconstruite\n");
					return false;
				}
				g.order.Resize(nt);
				g.noeuds.Resize(nn);
				memory::NkMemCopy(g.order.Data(), o.Data() + head, nt * sizeof(uint32));
				memory::NkMemCopy(g.noeuds.Data(), o.Data() + head + nt * sizeof(uint32), nn * sizeof(Node));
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
						const Node &n = g.noeuds[i];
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
					g.noeuds.Clear();
					NkPrintfOutput("[traceur] BVH : cache REFUSE (ordre ou noeuds hors bornes) -- reconstruite\n");
					return false;
				}
				NkPrintfOutput("[traceur] BVH : RELUE du cache en %.0f ms (%llu noeuds) : %s\n",
							   (NkChrono::Now() - t0).ToMilliseconds(), (unsigned long long)nn, path);
				return true;
			}

			void WriteBvhCache(const Scene &g, usize nt) {
				char path[600];
				uint64 fingerprint = 0;
				if (!BvhCachePath(g, nt, path, sizeof(path), &fingerprint))
					return;
				const usize nn = g.noeuds.Size();
				const uint32 en[4] = {kBvhMagique, kBvhVersion, (uint32)nt, (uint32)nn};
				const usize head = sizeof(en) + sizeof(fingerprint);
				NkVector<nk_uint8> o;
				o.Resize(head + nt * sizeof(uint32) + nn * sizeof(Node));
				memory::NkMemCopy(o.Data(), en, sizeof(en));
				memory::NkMemCopy(o.Data() + sizeof(en), &fingerprint, sizeof(fingerprint));
				memory::NkMemCopy(o.Data() + head, g.order.Data(), nt * sizeof(uint32));
				memory::NkMemCopy(o.Data() + head + nt * sizeof(uint32), g.noeuds.Data(), nn * sizeof(Node));
				const bool ok = NkFile::WriteAllBytes(path, o);
				NkPrintfOutput("[traceur] BVH : cache %s (%.0f Mo) : %s\n", ok ? "ecrit" : "NON ecrit",
							   (float64)o.Size() / 1048576.0, path);
			}

			// (04/12/2026) LA CASE de la grille des lampes ou tombe p ; -1 hors de la grille (ou sans grille)
			int32 CaseGrille(const Scene &g, V3 p) {
				if (!g.grille)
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
			float32 QCase(const Scene &g, int32 c, int32 i) {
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
			void GrilleDesLampes(Scene &g) {
				g.grille = false;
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
				g.grilleMutation = env::GetEnvVar("NK_TRACEUR_GRILLE_LAMPES_MUTATION") != nullptr;
				const NkScSource *SRC = g.s.sources.Data();
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				auto oneCell = [&](nk_size c) {
					constexpr int32 kT = 48;
					const int32 ix = (int32)(c % (usize)g.grN[0]);
					const int32 iy = (int32)((c / (usize)g.grN[0]) % (usize)g.grN[1]);
					const int32 iz = (int32)(c / ((usize)g.grN[0] * (usize)g.grN[1]));
					const V3 ctr =
						Mk(g.grMin[0] + ((float32)ix + 0.5f) * side, g.grMin[1] + ((float32)iy + 0.5f) * side,
						   g.grMin[2] + ((float32)iz + 0.5f) * side);
					// 1. les kT lampes de plus forte puissance / d2 au centre
					int32 id[kT];
					float32 e[kT];
					int32 n = 0;
					for (usize i = 0; i < ns; ++i) {
						const V3 dv = Mk(SRC[i].p[0], SRC[i].p[1], SRC[i].p[2]) - ctr;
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
					const V3 pts[5] = {ctr, ctr + Mk(h, h, h), ctr + Mk(h, -h, -h), ctr + Mk(-h, h, -h),
									   ctr + Mk(-h, -h, h)};
					for (int32 k = 0; k < n; ++k) {
						const NkScSource &q = SRC[id[k]];
						const V3 pl = Mk(q.p[0], q.p[1], q.p[2]);
						float32 vis = 0.f;
						for (int32 j = 0; j < 5; ++j) {
							const V3 dv = pl - pts[j];
							const float32 dl = Root(Max(Dot(dv, dv), 1e-8f));
							const float32 tmax = dl - q.radius - 2e-3f;
							if (tmax <= 0.f) {
								vis += 1.f;
								continue;
							}
							const V3 tr = Transmission(g, pts[j], dv * (1.f / dl), tmax);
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
				g.grille = true; // apres la mesure : CaseGrille ne sert qu'aux rendus
				usize pleines = 0;
				for (usize c = 0; c < nc; ++c)
					if (g.grIdx[c * (usize)kGrK] >= 0)
						++pleines;
				NkPrintfOutput("[traceur] GRILLE DES LAMPES : %d x %d x %d cases de %.2f m (%llu eclairees sur %llu), "
							   "%d lampes par case, "
							   "%.0f %% des candidates dans la case%s, %.0f ms\n",
							   (int)g.grN[0], (int)g.grN[1], (int)g.grN[2], (float64)side, (unsigned long long)pleines,
							   (unsigned long long)nc, (int)kGrK, (float64)(g.grAlpha * 100.f),
							   g.grilleMutation ? " -- MUTATION : poids sans le melange" : "",
							   (NkChrono::Now() - t0).ToMilliseconds());
			}

			bool PrepareInternal(Scene &g, const char *mapsFolder) {
				Hist().valid = false; // (17/11) une autre scene : l'historique du debruitage temporel tombe
				g.isReady = false;
				g.tris.Clear();
				g.noeuds.Clear();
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
					Triangle t;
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
					g.noeuds.PushBack(Node{});
					Build(g, 0, 0, (int32)nt, 0);
					WriteBvhCache(g, nt);
				}
				// cartes de couleur (classes employees)
				for (int32 c = 0; c < NK_MaterialClass_Count; ++c) {
					g.cartes[c].w = 0;
					bool sert = false;
					for (usize m = 0; m < g.s.mats.Size(); ++m)
						if (g.s.mats[m].classe == c)
							sert = true;
					if (!sert || !mapsFolder || !NkMatiereDe(c).cartes)
						continue;
					char ch[600];
					NkMaterialPath(c, mapsFolder, 0, ch, 600);
					NkImage im;
					if (!im.Load(ch, 4) || im.Width() <= 0)
						continue;
					Map &k = g.cartes[c];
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
					int32 lues = 0, illisibles = 0;
					// une carte par CLE (le chemin ; « couleur|orm » pour une photo), chargee une fois ; -1 :
					// illisible. `orm` : la rugosite (son vert) passe dans l'alpha (13/11, les photos CC0)
					auto charger = [&](const char *ch, const char *orm, float32 scale, const char *what) -> int32 {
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
						ObjectMap co;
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
						++lues;
						return (int32)g.cobj.Size() - 1;
					};
					for (usize m = 0; m < g.s.mats.Size(); ++m) {
						const NkScMateriau &M = g.s.mats[m];
						const float32 ech = M.scaleMap > 0.f ? M.scaleMap : 0.f;
						g.mapOf[m] = M.map[0]
										 ? charger(M.map, (M.ormMap[0] && ech > 0.f) ? M.ormMap : nullptr, ech, M.name)
										 : -1;
						g.normalOf[m] = (M.normalMap[0] && ech > 0.f) ? charger(M.normalMap, nullptr, ech, M.name) : -1;
					}
					if (lues || illisibles)
						NkPrintfOutput("[traceur] cartes d'objet : %d lue(s), %d illisible(s)\n", (int)lues,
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
					GrilleDesLampes(g);
				g.isReady = nt > 0;
				return g.isReady;
			}
		} // namespace

		// (19/11/2026) le dossier des cartes de la derniere preparation (NkTcSetLights le compare)
		static char sPreparedFolder[600] = {0};
		static bool sPreparedFolderNull = true;

		bool NkTcPreparer(const NkScArchviz &s, const char *mapsFolder, NkTcStats *stats) {
			const NkElapsedTime t0 = NkChrono::Now();
			Scene &g = G();
			g.s = s;
			const bool ok = PrepareInternal(g, mapsFolder);
			sPreparedFolderNull = mapsFolder == nullptr; //
			NkSnprintf(sPreparedFolder, sizeof(sPreparedFolder), "%s", mapsFolder ? mapsFolder : "");
			if (stats) {
				stats->msPreparation = (NkChrono::Now() - t0).ToMilliseconds();
				stats->fils = (int32)threading::NkThreadPool::GetGlobal().GetNumWorkers();
			}
			NkPrintfOutput("[traceur] PREPARE : %u triangles, %u noeuds de BVH, %u sources, %.0f ms\n",
						   (unsigned)g.tris.Size(), (unsigned)g.noeuds.Size(), (unsigned)g.s.sources.Size(),
						   (NkChrono::Now() - t0).ToMilliseconds());
			return ok;
		}

		// (19/11/2026) LES SEULES LUMIERES (critere L, Tests\temps_reel_realiste\listes\
		// critere_l_lumieres_seules.txt). La comparaison est octet pour octet : deux octets egaux ne cachent jamais
		// deux valeurs differentes ; un octet de bourrage ou de fin de chaine different ne fait que refuser
		// (NkTcPreparer suit).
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
			Scene &g = G();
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
			GrilleDesLampes(g); // (04/12/2026) les lampes ont change : la grille aussi (sans la variable : rien)
			return true;
		}

		static bool Finaliser(const NkTcCamera &cam, const NkTcSettings &r, const char *png, const Buffers &tb,
							  float64 msRender, uint64 rays, const char *materiel, NkTcStats *stats);

		// (13/11) le milieu participant d'un rendu (NkTcSettings.vol*) : la boite donnee, ou celle de la scene
		void NkTcSetMedium(const NkTcSettings &r) {
			Scene &g = G();
			gMiddle = Middle();
			if (r.volDensite <= 0.f)
				return;
			gMiddle.active = true;
			gMiddle.sigma = r.volDensite;
			gMiddle.albedo = Max(0.f, Min(1.f, r.volAlbedo));
			gMiddle.g = Max(-0.95f, Min(0.95f, r.volG));
			if (r.givenBoxVol) {
				gMiddle.mn = Mk(r.volBoite[0], r.volBoite[1], r.volBoite[2]);
				gMiddle.mx = Mk(r.volBoite[3], r.volBoite[4], r.volBoite[5]);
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
			auto preparer = [&](float32 ciel, V3 sol, float32 E) -> bool {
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
				return NkTcPreparer(s, nullptr, nullptr);
			};
			// la radiance moyenne (sur les trois canaux) de n chemins partis de l'origine dans la direction d
			auto measure = [&](const NkTcSettings &r, V3 d, int32 n, uint64 seed) -> float64 {
				Scene &g = G();
				Ctx c;
				c.r = &r;
				c.soleil = Norm(Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]));
				c.soleilE = Mk(g.s.sunColor[0], g.s.sunColor[1], g.s.sunColor[2]) * g.s.soleilE;
				c.cosSoleil = g.s.sunCosHalfAngle; // (03/12/2026) le type de ciel ; avant 0.99998918f
				c.rays = 0;
				c.nonFinis = 0;
				float64 sum = 0.0;
				for (int32 i = 0; i < n; ++i) {
					Rng rng{Blend(seed ^ ((uint64)(uint32)i * 0x9E3779B97F4A7C15ULL) ^ 0x3E1E3E1EULL)};
					V3 a{1.f, 1.f, 1.f}, nn{0.f, 1.f, 0.f};
					float32 zz = 1e4f;
					const V3 L = Path(g, c, Mk(0.f, 0.f, 0.f), Norm(d), rng, a, nn, zz);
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
			const V3 dirs[6] = {Mk(1.f, 0.f, 0.f),	Mk(-1.f, 0.f, 0.f),		Mk(0.f, 0.f, 1.f),
								Mk(0.f, 0.f, -1.f), Mk(0.6f, 0.48f, 0.64f), Mk(-0.3f, -0.9f, 0.3f)};
			// 1. le four blanc
			if (preparer(1.f, Mk(0.f, 1.f, 0.f), 0.f)) {
				r.rebonds = 64;
				r.volDensite = 0.5f;
				r.volAlbedo = 1.f;
				r.volG = 0.6f;
				const float32 b[6] = {-3.f, -3.f, -3.f, 3.f, 3.f, 3.f};
				for (int32 k = 0; k < 6; ++k)
					r.volBoite[k] = b[k];
				NkTcSetMedium(r);
				float64 m = 0.0;
				for (int32 k = 0; k < 6; ++k)
					m += measure(r, dirs[k], 20000, 101u + (uint64)k) / 6.0;
				verdict(relatif(m, 1.0) < 0.01, "four blanc (albedo 1) : radiance moyenne", m, 1.0);
			} else
				verdict(false, "four blanc : preparation", 0.0, 1.0);
			// 2. la diffusion simple, soleil vertical, regard horizontal : 3 m de milieu devant, 1 m au-dessus
			const float64 sig = 0.3, alb = 0.8, gg = 0.6;
			if (preparer(0.f, Mk(0.f, 1.f, 0.f), 1.f)) {
				r.rebonds = 0;
				r.volDensite = (float32)sig;
				r.volAlbedo = (float32)alb;
				r.volG = (float32)gg;
				const float32 b[6] = {-3.f, -1.f, -3.f, 3.f, 1.f, 3.f};
				for (int32 k = 0; k < 6; ++k)
					r.volBoite[k] = b[k];
				NkTcSetMedium(r);
				float64 m = 0.0;
				for (int32 k = 0; k < 4; ++k)
					m += measure(r, dirs[k], 40000, 201u + (uint64)k) / 4.0;
				const float64 att = alb * phase(0.0, gg) * math::NkExp(-sig) * (1.0 - math::NkExp(-3.0 * sig));
				verdict(relatif(m, att) < 0.015, "diffusion simple, soleil vertical (vol libre, ombre)", m, att);
			} else
				verdict(false, "diffusion simple : preparation", 0.0, 1.0);
			// 3. le soleil a 45 deg : face et dos
			if (preparer(0.f, Norm(Mk(1.f, 1.f, 0.f)), 1.f)) {
				r.rebonds = 0;
				const float32 b[6] = {-1000.f, -1.f, -1000.f, 1000.f, 1.f, 1000.f};
				for (int32 k = 0; k < 6; ++k)
					r.volBoite[k] = b[k];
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
				Rng rng{Blend(401u)};
				const V3 d = Mk(0.f, 0.f, 1.f);
				float64 s = 0.0;
				const int32 n = 200000;
				for (int32 i = 0; i < n; ++i)
					s += (float64)Dot(SampleHG(d, GMiddle(), rng), d);
				s /= (float64)n;
				verdict((s - gg < 0.0 ? gg - s : s - gg) < 0.005, "phase tiree : moyenne de cos(theta) = g", s, gg);
			}
			gMiddle = Middle();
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
		int32 NkTcBancVitre() {
			int32 failures = 0;
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected, float64 sigma) {
				NkPrintfOutput("[vitre-banc] %-46s mesure %.5f attendu %.5f (ecart %+.2f %%, sigma %.2f %%) : %s\n",
							   what, mesure, expected, (mesure / expected - 1.0) * 100.0, sigma / expected * 100.0,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			gMiddle = Middle();
			gBenchDiskOnly = false;
			const float32 cosA = math::NkCos(20.f * kPi / 180.f);

			// une scene : des quadrilateres (x0 z0 x1 z1 a la hauteur y, normale +-y), chacun de sa matiere
			struct Quad {
					float32 x0, z0, x1, z1, y, ny;
					int32 mat;
			};

			auto preparer = [&](const Quad *q, int32 nq) -> bool {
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
				return NkTcPreparer(s, nullptr, nullptr);
			};
			// la radiance moyenne (trois canaux) de n chemins partis de o dans la direction d ; sigma : l'erreur-type
			NkTcSettings r;
			r.regulariser = false;
			r.withoutSky = true;
			r.rebonds = 8;
			auto measure = [&](V3 o, V3 d, int32 n, uint64 seed, float64 &sigma) -> float64 {
				Scene &g = G();
				Ctx c;
				c.r = &r;
				c.soleil = Norm(Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]));
				c.soleilE = Mk(g.s.sunColor[0], g.s.sunColor[1], g.s.sunColor[2]) * g.s.soleilE;
				c.cosSoleil = g.s.sunCosHalfAngle;
				c.rays = 0;
				c.nonFinis = 0;
				float64 sum = 0.0, sum2 = 0.0;
				for (int32 i = 0; i < n; ++i) {
					Rng rng{Blend(seed ^ ((uint64)(uint32)i * 0x9E3779B97F4A7C15ULL) ^ 0x5EC5EC5EULL)};
					V3 a{1.f, 1.f, 1.f}, nn{0.f, 1.f, 0.f};
					float32 zz = 1e4f;
					const V3 L = Path(g, c, o, Norm(d), rng, a, nn, zz);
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
			if (preparer(sc1, 3)) {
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
			if (preparer(sc3, 3) && d1 > 0.0) {
				float64 sg = 0.0;
				const float64 m3 = measure(Mk(0.f, 5.f, 0.f), Mk(0.f, 1.f, 0.f), N, 503u, sg);
				const float64 a3 = d1 * RsurT, s3 = math::NkSqrt(sg * sg + (sd1 * RsurT) * (sd1 * RsurT));
				verdict(deviation(m3, a3) <= bound(3.0 * s3, 0.01 * a3), "3. plafond, soleil reflechi par la vitre", m3,
						a3, s3);
			} else
				verdict(false, "3 : preparation", 0.0, 1.0, 0.0);
			return failures;
		}

		bool NkTcRendre(const NkTcCamera &cam, const NkTcSettings &r, const char *png, NkTcStats *stats) {
			Scene &g = G();
			if (!g.isReady)
				return false;
			NkTcSetMedium(r);
			Buffers tb;
			InitTampons(tb, cam.L, cam.H);
			const NkElapsedTime t0 = NkChrono::Now();
			uint64 rays = 0;
			int32 passe = 0;
			gNonFinis = 0;
			gNoeuds = 0;
			gTriangles = 0;
			// (13/11) l'echantillonnage adaptatif : le plancher de luminance se pose apres le minimum d'echantillons
			// (une fraction de la luminance moyenne de l'image), puis les pixels convergés sont sautes ; on s'arrete
			// quand moins de 0,2 % des pixels restent actifs
			NkTcSettings ra = r;
			ra.adaptFloor = 0.f;
			const usize npx = (usize)cam.L * (usize)cam.H;
			// (18/12/2026) LE GRAIN PAR PAQUETS (NkZonesReglage.h) : des paquets de `adaptPaquet`
			// echantillons, l'etat de chaque pixel, et le masque des pixels actifs pose entre deux paquets ; sinon le
			// chemin d'avant (paquets de 4, critere par echantillon)
			const bool parPaquets = r.adaptThreshold > 0.f && r.adaptPaquet > 0;
			const int32 packetSize = parPaquets ? (r.adaptPaquet < 64 ? r.adaptPaquet : 64) : 4;
			if (parPaquets) {
				tb.paquets.Resize(npx);
				tb.active.Resize(npx);
				for (usize i = 0; i < npx; ++i) {
					tb.paquets[i] = NkAdPixel{};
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
							s += Lum(Mk(tb.sum[i * 3], tb.sum[i * 3 + 1], tb.sum[i * 3 + 2])) / Max(tb.nb[i], 1.f);
						ra.adaptFloor = Max(1e-6f, r.adaptRelativeFloor * (float32)(s / (float64)npx));
					}
					usize actives = 0;
					if (parPaquets) {
						NkAdCriterion cr;
						cr.threshold = r.adaptThreshold;
						cr.minimum = r.adaptMin;
						cr.plafond = r.spp;
						cr.floorValue = ra.adaptFloor;
						actives = (usize)NkAdMask(tb.paquets.Data(), cam.L, cam.H, cr, tb.active.Data());
					} else
						for (usize i = 0; i < npx; ++i)
							if (!PixelConverge(tb.sum.Data() + i * 3, tb.lum2[i], tb.nb[i], ra))
								++actives;
					if ((float64)actives < 0.002 * (float64)npx)
						break;
				}
			}
			const float64 msRender = (NkChrono::Now() - t0).ToMilliseconds();
			const bool ok = Finaliser(cam, r, png, tb, msRender, rays, "processeur", stats);
			gMiddle = Middle(); // (13/11) le milieu ne survit pas au rendu (les sondes, le rendu suivant)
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
			img.qualite = !qu ? 0 : qu[0] == 'r' ? 4 : qu[0] == 'e' ? 5 : qu[0] == 'h' ? 6 : 0;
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
		static bool Finaliser(const NkTcCamera &cam, const NkTcSettings &r, const char *png, const Buffers &tbImage,
							  float64 msRender, uint64 rays, const char *materiel, NkTcStats *stats) {
			Scene &g = G();
			// (24/11/2026, film-final-maison) LE TEMPS DE CHAQUE ETAPE de la fin d'image (le film trace : ~6 s par
			// image hors rendu et hors OIDN) : une ligne « [traceur] FIN D'IMAGE » par image ecrite
			const NkElapsedTime tF0 = NkChrono::Now();
			// (17/11/2026) LE DEBRUITAGE TEMPOREL (NkTcSettings.temporel) : les sommes de l'image recoivent
			// l'historique reprojete AVANT tout le reste (moyennes, balance, exposition, debruiteur) ; sans lui,
			// l'image seule
			Buffers tbTemporel;
			const Buffers &tb = Temporel(cam, r, tbImage, tbTemporel) ? tbTemporel : tbImage;
			const NkElapsedTime tF1 = NkChrono::Now();
			NkVector<float32> rgb, alb, nrm, z, var, dir, varI;
			Moyennes(tb, cam.L, cam.H, rgb, alb, nrm, z, var, dir, varI);
			const NkElapsedTime tF2 = NkChrono::Now();
			// (10/11/2026) LA BALANCE DES BLANCS, sur la radiance (avant l'exposition et le debruiteur) :
			// une temperature a neutraliser (K, la teinte de NkLightEffectiveColor), ou la moyenne d'une
			// fenetre posee sur une surface blanche. Gains a luminance constante : seule la teinte bouge.
			if (r.balanceK > 0.f || r.balanceX >= 0 || r.balanceMonde) {
				V3 teinte{1.f, 1.f, 1.f};
				const char *what = "temperature";
				if (r.balanceMonde && !(r.balanceX >= 0 && r.balanceY >= 0)) {
					// (12/11) la teinte MOYENNE : en argile, celle des seules surfaces d'argile (albedo 0,8 : le
					// ciel et les vitres, d'albedo 1, n'y entrent pas)
					what = r.argile ? "argile moyenne" : "image moyenne";
					V3 s{0.f, 0.f, 0.f};
					int32 nb = 0;
					const usize n = (usize)cam.L * (usize)cam.H;
					for (usize i = 0; i < n; ++i) {
						if (r.argile && Abs(alb[i * 3 + 1] - kArgileAlbedo) > 0.02f)
							continue;
						s = s + Mk(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2]);
						++nb;
					}
					if (nb > 0)
						teinte = s * (1.f / (float32)nb);
				} else if (r.balanceX >= 0 && r.balanceY >= 0) {
					what = "surface blanche";
					V3 s{0.f, 0.f, 0.f};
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
						teinte = s * (1.f / (float32)nb);
				} else {
					NkLightDesc ld;
					ld.color = {1.f, 1.f, 1.f};
					ld.temperatureK = r.balanceK;
					const NkVec3f t = NkLightEffectiveColor(ld);
					ld.temperatureK = 6500.f;
					const NkVec3f b = NkLightEffectiveColor(ld);
					teinte = Mk(t.x / Max(b.x, 1e-4f), t.y / Max(b.y, 1e-4f), t.z / Max(b.z, 1e-4f));
				}
				const float32 lt = Lum(teinte);
				const V3 gain = Mk(lt / Max(teinte.x, 1e-6f), lt / Max(teinte.y, 1e-6f), lt / Max(teinte.z, 1e-6f));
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
					const float32 l = Lum(Mk(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2]));
					rgb[i * 3] = rgb[i * 3 + 1] = rgb[i * 3 + 2] = l;
					const float32 ld = Lum(Mk(dir[i * 3], dir[i * 3 + 1], dir[i * 3 + 2])); // (13/11) le direct suit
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
					sl += math::NkLog((float64)Lum(Mk(rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2])) + 1e-4);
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
				NkFinitionAppliquer(r.end, rgb.Data(), cam.L, cam.H, 18.f / Max(1.f, cam.focaleMM));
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
				stats->sppFaits = tb.spp;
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
						   rays ? (float64)gNoeuds / (float64)rays : 0.0,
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
							   (double)r.adaptThreshold, (int)r.adaptMin, (int)r.adaptPaquet);
			}
			NkFflush(NkStdStream::NK_StdStream_Output);
			return ok;
		}

		// =====================================================================
		//  (10/11) LES RAYONS D'UNE SONDE (NkSondesIrradiance.cpp)
		// =====================================================================
		bool NkTcProbeRays(const float32 o[3], const float32 *dirs, int32 n, uint64 seed, float32 dmax,
						   const NkTcSettings &r, float32 *rad3, float32 *dist, uint8 *dos, uint64 *rays) {
			Scene &g = G();
			if (!g.isReady || !dirs || n <= 0)
				return false;
			Ctx c;
			c.r = &r;
			c.soleil = Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]);
			c.soleilE = Mk(g.s.sunColor[0], g.s.sunColor[1], g.s.sunColor[2]) * g.s.soleilE;
			c.cosSoleil = g.s.sunCosHalfAngle; // (03/12/2026) le type de ciel ; avant 0.99998918f
			c.rays = 0;
			c.nonFinis = 0;
			c.sonde = true;
			const V3 po = Mk(o[0], o[1], o[2]);
			for (int32 i = 0; i < n; ++i) {
				const V3 d = Norm(Mk(dirs[i * 3], dirs[i * 3 + 1], dirs[i * 3 + 2]));
				Rng rng{Blend(seed ^ ((uint64)(uint32)i * 0x9E3779B97F4A7C15ULL) ^ 0x5D0E5D0EULL)};
				// le premier impact (le verre compris : pour la VISIBILITE, une vitre est un mur) et sa
				// face : « dos » = le rayon frappe l'arriere de la surface (la normale du maillage)
				Impact h;
				++c.rays;
				float32 t = dmax;
				uint8 arriere = 2; // 2 : le rayon s'echappe vers le ciel (aucun impact)
				if (Tracer(g, po, d, 1e6f, h)) {
					arriere = 0;
					t = Min(h.t, dmax);
					const Triangle &tr = g.tris.Data()[h.sorting];
					const NkScMateriau &m = g.s.mats.Data()[tr.mat];
					if (m.transmission <= 0.5f) {
						const float32 w0 = 1.f - h.b1 - h.b2;
						const float32 *N = g.s.N.Data();
						const V3 ns = Mk(N[tr.i0 * 3] * w0 + N[tr.i1 * 3] * h.b1 + N[tr.i2 * 3] * h.b2,
										 N[tr.i0 * 3 + 1] * w0 + N[tr.i1 * 3 + 1] * h.b1 + N[tr.i2 * 3 + 1] * h.b2,
										 N[tr.i0 * 3 + 2] * w0 + N[tr.i1 * 3 + 2] * h.b1 + N[tr.i2 * 3 + 2] * h.b2);
						arriere = Dot(ns, d) > 0.f ? 1u : 0u;
					}
				}
				V3 a{1.f, 1.f, 1.f}, nn{0.f, 1.f, 0.f};
				float32 zz = 1e4f;
				V3 Lc = Path(g, c, po, d, rng, a, nn, zz);
				if (!(Lc.x == Lc.x && Lc.y == Lc.y && Lc.z == Lc.z) || Lc.x > 1e20f || Lc.y > 1e20f || Lc.z > 1e20f)
					Lc = V3{0.f, 0.f, 0.f};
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
			Scene &g = G();
			if (!g.isReady || !o || !d || !tr3)
				return false;
			const V3 t = Transmission(g, Mk(o[0], o[1], o[2]), Norm(Mk(d[0], d[1], d[2])), tmax);
			tr3[0] = t.x;
			tr3[1] = t.y;
			tr3[2] = t.z;
			return true;
		}

		// (09/12/2026) les lampes de la scene preparee (les sondes de reflet, NkSondesReflet.cpp) ; nul sans scene
		const NkScSource *NkTcSources(usize &n) {
			Scene &g = G();
			n = g.isReady ? g.s.sources.Size() : 0u;
			return n > 0u ? g.s.sources.Data() : nullptr;
		}

		// (09/12/2026) L'ECLAIREMENT DIRECT D'UN POINT par TOUTES les sources de la scene (la carte de lumiere,
		// NkLightMap.cpp) : l'intensite, le cone et la distance de Directe, sans tirage. Les rayons d'ombre vont vers
		// des points FIXES de la sphere de la source (un tetraedre) : aucun grain dans la carte.
		bool NkTcEclairementDirect(const float32 p[3], const float32 n[3], float32 threshold, float32 rgb[3],
								   uint64 *rays, bool corner) {
			Scene &g = G();
			if (!g.isReady || !p || !n || !rgb)
				return false;
			rgb[0] = rgb[1] = rgb[2] = 0.f;
			const V3 o = Mk(p[0], p[1], p[2]), no = Mk(n[0], n[1], n[2]);
			const usize ns = g.s.sources.Size();
			const NkScSource *SRC = g.s.sources.Data();
			auto part = [&](const NkScSource &q) { // l'eclairement sans ombre, sans couleur (Directe, « ph »)
				const V3 dv = Mk(q.p[0], q.p[1], q.p[2]) - o;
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
			V3 E{0.f, 0.f, 0.f}, remaining{0.f, 0.f, 0.f}, tr{0.f, 0.f, 0.f};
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
					V3 t{0.f, 0.f, 0.f};
					for (int32 k = 0; k < tirages; ++k) {
						const float32 z = 1.f - 2.f * alea(), a = 2.f * kPi * alea(), rz = Root(Max(0.f, 1.f - z * z));
						const V3 dv =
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
				const V3 c = Mk(q.color[0], q.color[1], q.color[2]) * ph;
				if (ph < threshold * total) { // trop faible pour un rayon a elle : la visibilite moyenne des autres
					remaining = remaining + c;
					continue;
				}
				const int32 points = ph > 0.01f * total ? 4 : 1;
				const bool same = prec && precPoints >= points && prec->p[0] == q.p[0] && prec->p[1] == q.p[1] &&
								  prec->p[2] == q.p[2] && prec->radius == q.radius;
				if (!same) {
					tr = V3{0.f, 0.f, 0.f};
					for (int32 k = 0; k < points; ++k) {
						V3 target = Mk(q.p[0], q.p[1], q.p[2]);
						// un seul point : le CENTRE. Un coin fixe de la sphere, essaye et mesure (NkClBancDirect), perd
						// 7 % sur les sols (0,927 de la reference contre 0,984) : il ne sert plus que de contre-epreuve
						const int32 c4 = points > 1 ? k : (int32)((i * 2654435761ull >> 7) & 3ull);
						if (points > 1 || corner)
							target = target + Mk(kCorners[c4][0], kCorners[c4][1], kCorners[c4][2]) * q.radius;
						const V3 dv = target - o;
						const float32 dl = Root(Max(Dot(dv, dv), 1e-8f));
						++ry;
						tr = tr + Transmission(g, o, dv * (1.f / dl), dl - 2e-3f) * (1.f / (float32)points);
					}
					prec = &q;
					precPoints = points;
				}
				E = E + Mul(c, tr);
				vu += ph * Lum(tr);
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
		// coordinateur, 05/12) ; prouvee (banc du processeur NkTcBancVitre ; carte : P8a, criteres_regle_spec.txt S2),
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
			Scene &g = G();
			if (!g.isReady)
				return false;
			static const bool mutation = env::GetEnvVar("NK_RTX_ORDRE_MUTATION") != nullptr;
			const usize n = g.order.Size();
			pos.Resize(n * 9u);
			for (usize i = 0; i < n; ++i) {
				const Triangle &t = g.tris[mutation ? i : g.order[i]];
				const V3 v1 = t.v0 + t.e1, v2 = t.v0 + t.e2;
				const float32 p9[9] = {t.v0.x, t.v0.y, t.v0.z, v1.x, v1.y, v1.z, v2.x, v2.y, v2.z};
				for (int32 k = 0; k < 9; ++k)
					pos[i * 9u + (usize)k] = p9[k];
			}
			return n > 0;
		}

		// (20/11/2026) LES PORTAILS DE LUMIERE (l'idee publiee de Corona et de Cycles ; aucune ligne de
		// leur code) : les vitres de la scene preparee deviennent des RECTANGLES par lesquels le nuanceur tire le ciel
		// (traceur_chemins.comp.nksl, NK_PORTAILS). Les triangles de vitre (transmission > 0,5) se groupent par
		// composante connexe (sommets confondus au millimetre) et par plan (normale a 18 degres, 2 cm) ; chaque groupe
		// donne son rectangle englobant dans son plan (U horizontal, V selon la pente) ; les couches d'un meme vitrage
		// (double vitrage : quatre faces) n'en gardent qu'une (la plus grande) ; un rectangle n'est un PORTAIL que s'il
		// s'ouvre sur le dehors d'un seul cote (32 rayons par face : au moins 15 % s'echappent vers le ciel d'un cote,
		// au plus la moitie de cela de l'autre) -- le verre d'un meuble, enferme, n'en est pas un. 128 portails au plus
		// (les plus grands).
		namespace {
			struct PortalRect {
					V3 c{0.f, 0.f, 0.f}, U{0.f, 0.f, 0.f}, V{0.f, 0.f, 0.f}, n{0.f, 0.f, 0.f};
					float32 aire = 0.f;
			};

			struct GlassGroup {
					int32 root = -1, next = -1;
					V3 n0{0.f, 0.f, 0.f}; // la normale du premier triangle (la cle du plan)
					float32 plan0 = 0.f;  // sa distance a l'origine
					float32 sumPlan = 0.f, aire = 0.f;
					float32 bmn[2] = {1e30f, 1e30f}, bmx[2] = {-1e30f, -1e30f};
			};

			int32 FindRoot(NkVector<int32> &parent, int32 a) {
				while (parent[(usize)a] != a) {
					parent[(usize)a] = parent[(usize)parent[(usize)a]];
					a = parent[(usize)a];
				}
				return a;
			}

			void AxesPortail(V3 n, V3 &U, V3 &V) {
				U = Abs(n.y) < 0.9f ? Norm(Cross(n, Mk(0.f, 1.f, 0.f))) : Norm(Cross(n, Mk(1.f, 0.f, 0.f)));
				V = Norm(Cross(n, U));
			}

			// la part des 32 rayons partis de `o` dans l'hemisphere de `n` qui s'echappent vers le ciel (les vitres
			// passent)
			float32 PartDuCiel(const Scene &g, V3 o, V3 n) {
				V3 t, b;
				Base(n, t, b);
				int32 freeList = 0;
				for (int32 k = 0; k < 32; ++k) {
					const float32 u = ((float32)k + 0.5f) / 32.f;
					const float32 ct = Root(1.f - u), st = Root(u), ph = 2.39996323f * (float32)k;
					const V3 d = Norm(t * (st * math::NkCos(ph)) + b * (st * math::NkSin(ph)) + n * ct);
					if (Lum(TransmissionSurfaces(g, o, d, 1e6f)) > 0.f)
						++freeList;
				}
				return (float32)freeList / 32.f;
			}

			void PortailsDeLaScene(const Scene &g, NkVector<PortalRect> &output) {
				const NkElapsedTime t0 = NkChrono::Now();
				output.Clear();
				NkVector<uint32> vitres;
				for (usize i = 0; i < g.tris.Size(); ++i) {
					const Triangle &t = g.tris[i];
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
				auto sommet = [&](V3 p) -> int32 {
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
					const Triangle &t = g.tris[vitres[i]];
					const V3 p3[3] = {t.v0, t.v0 + t.e1, t.v0 + t.e2};
					for (int32 j = 0; j < 3; ++j)
						triangleVertices[i * 3u + (usize)j] = sommet(p3[j]);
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
				NkVector<GlassGroup> groups;
				NkVector<int32> groupOf;
				groupOf.Resize(vitres.Size());
				for (usize i = 0; i < vitres.Size(); ++i) {
					const Triangle &t = g.tris[vitres[i]];
					const V3 cr = Cross(t.e1, t.e2);
					const float32 l = Root(Dot(cr, cr));
					const V3 n = cr * (1.f / l);
					const float32 aire = 0.5f * l, pl = Dot(n, t.v0);
					const int32 r = FindRoot(parent, triangleVertices[i * 3u]);
					int32 gi = head[(usize)r];
					while (gi >= 0 &&
						   !(Dot(groups[(usize)gi].n0, n) > 0.95f && Abs(groups[(usize)gi].plan0 - pl) < 0.02f))
						gi = groups[(usize)gi].next;
					if (gi < 0) {
						GlassGroup G;
						G.root = r;
						G.n0 = n;
						G.plan0 = pl;
						G.next = head[(usize)r];
						groups.PushBack(G);
						gi = (int32)groups.Size() - 1;
						head[(usize)r] = gi;
					}
					GlassGroup &G = groups[(usize)gi];
					G.sumPlan += pl * aire;
					G.aire += aire;
					groupOf[i] = gi;
				}
				// le rectangle englobant de chaque groupe, dans son plan
				for (usize i = 0; i < vitres.Size(); ++i) {
					GlassGroup &G = groups[(usize)groupOf[i]];
					V3 U, V;
					AxesPortail(G.n0, U, V);
					const Triangle &t = g.tris[vitres[i]];
					const V3 p3[3] = {t.v0, t.v0 + t.e1, t.v0 + t.e2};
					for (int32 j = 0; j < 3; ++j) {
						const float32 u = Dot(p3[j], U), v = Dot(p3[j], V);
						G.bmn[0] = Min(G.bmn[0], u);
						G.bmx[0] = Max(G.bmx[0], u);
						G.bmn[1] = Min(G.bmn[1], v);
						G.bmx[1] = Max(G.bmx[1], v);
					}
				}
				NkVector<PortalRect> candidats;
				for (usize k = 0u; k < groups.Size(); ++k) {
					const GlassGroup &G = groups[k];
					const float32 du = G.bmx[0] - G.bmn[0], dv = G.bmx[1] - G.bmn[1];
					// 20 x 20 cm au moins, et le rectangle rempli au moins au tiers (pas un groupe en diagonale)
					if (du * dv < 0.04f || G.aire < 0.3f * du * dv)
						continue;
					V3 U, V;
					AxesPortail(G.n0, U, V);
					PortalRect P;
					P.n = G.n0;
					P.c = G.n0 * (G.sumPlan / G.aire) + U * G.bmn[0] + V * G.bmn[1];
					P.U = U * du;
					P.V = V * dv;
					P.aire = du * dv;
					candidats.PushBack(P);
				}
				// les plus grands d'abord (tri par insertion : quelques centaines)
				for (usize i = 1u; i < candidats.Size(); ++i) {
					const PortalRect x = candidats[i];
					usize j = i;
					while (j > 0u && candidats[j - 1u].aire < x.aire) {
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
					const PortalRect &P = candidats[i];
					const V3 cc = P.c + P.U * 0.5f + P.V * 0.5f;
					int32 deK = -1;
					for (usize k = 0u; k < output.Size() && deK < 0; ++k) {
						const PortalRect &K = output[k];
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
					NkVector<PortalRect> guards;
					for (usize k = 0u; k < output.Size(); ++k) {
						if (faces[k] >= 2)
							guards.PushBack(output[k]);
						else
							++oneFace;
					}
					output = guards;
				}
				float32 aireTot = 0.f;
				for (usize k = 0u; k < output.Size(); ++k)
					aireTot += output[k].aire;
				NkPrintfOutput("[traceur] PORTAILS (trr17) : %d triangle(s) de vitre, %d groupe(s), %d rectangle(s) ; "
							   "%d couche(s) d'un meme "
							   "vitrage, %d sans dehors d'un seul cote, %d a une seule face retire(s) ; %d PORTAIL(S), "
							   "%.2f m2, en %.0f ms\n",
							   (int)vitres.Size(), (int)groups.Size(), (int)candidats.Size(), (int)couches,
							   (int)enfermes, (int)oneFace, (int)output.Size(), (double)aireTot,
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
			void TachesDeLaScene(const Scene &g, const NkVector<PortalRect> &po, NkVector<PortalRect> &output,
								 NkVector<float32> &eclair) {
				const NkElapsedTime t0 = NkChrono::Now();
				output.Clear();
				eclair.Clear();
				V3 s = Mk(g.s.soleilDir[0], g.s.soleilDir[1], g.s.soleilDir[2]);
				const float32 ls = Root(Dot(s, s));
				const float32 E = (g.s.sunColor[0] + g.s.sunColor[1] + g.s.sunColor[2]) * g.s.soleilE / 3.f;
				if (ls < 1e-6f || E <= 0.f)
					return;
				s = s * (1.f / ls);
				if (s.y <= 0.f)
					return;
				NkVector<PortalRect> cand;
				NkVector<float32> candE;
				int32 withoutSun = 0, withoutPlan = 0;
				for (usize k = 0u; k < po.Size(); ++k) {
					const PortalRect &P = po[k];
					const float32 cn = Dot(P.n, s);
					if (Abs(cn) < 0.05f)
						continue;
					const V3 outsideIt = cn > 0.f ? P.n : P.n * -1.f; // le cote du soleil
					for (int32 i = 0; i < 2; ++i) {
						for (int32 j = 0; j < 2; ++j) {
							const V3 Us = P.U * 0.5f, Vs = P.V * 0.5f;
							const V3 a = P.c + Us * (float32)i + Vs * (float32)j;
							// la part du soleil qui passe ce quart (9 rayons d'ombre partis du dedans, a 5 cm : vitres
							// comprises)
							float32 vis = 0.f;
							for (int32 u = 0; u < 3; ++u) {
								for (int32 v = 0; v < 3; ++v) {
									const V3 q =
										a + Us * (((float32)u + 0.5f) / 3.f) + Vs * (((float32)v + 0.5f) / 3.f);
									vis += Lum(TransmissionSurfaces(g, q - outsideIt * 0.05f, s, 1e6f));
								}
							}
							vis /= 9.f;
							if (vis <= 1e-4f) {
								++withoutSun;
								continue;
							}
							// le plan touche par le rayon du centre, le long de -soleil, les vitres sautees (8 au plus)
							V3 o = a + Us * 0.5f + Vs * 0.5f - outsideIt * 0.02f;
							const V3 d = s * -1.f;
							bool plan = false;
							V3 hp = o, nh = s;
							for (int32 attempt = 0; attempt < 8; ++attempt) {
								Impact h;
								if (!Tracer(g, o, d, 1e6f, h))
									break;
								const Triangle &t = g.tris[(usize)h.sorting];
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
							PortalRect T;
							T.c = a - s * (Dot(a - hp, nh) / cs);
							T.U = Us - s * (Dot(Us, nh) / cs);
							T.V = Vs - s * (Dot(Vs, nh) / cs);
							T.n = nh;
							const V3 cr = Cross(T.U, T.V);
							T.aire = Root(Dot(cr, cr));
							if (T.aire < 1e-6f)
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
						const float32 phi = candE[k] * cand[k].aire;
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
				float32 aireTot = 0.f;
				for (usize k = 0u; k < output.Size(); ++k)
					aireTot += output[k].aire;
				NkPrintfOutput("[traceur] TACHES DE SOLEIL (guidage des rayons) : %d candidate(s) (%d quart(s) sans "
							   "soleil, %d sans plan) ; "
							   "%d TACHE(S) gardee(s), %.2f m2, en %.0f ms\n",
							   (int)cand.Size(), (int)withoutSun, (int)withoutPlan, (int)output.Size(), (double)aireTot,
							   (NkChrono::Now() - t0).ToMilliseconds());
				for (usize k = 0u; k < output.Size() && k < 8u; ++k)
					NkPrintfOutput("[traceur]   tache %d : coin %.2f %.2f %.2f, %.2f m2, normale %.2f %.2f %.2f, "
								   "eclairement %.3g\n",
								   (int)k, (double)output[k].c.x, (double)output[k].c.y, (double)output[k].c.z,
								   (double)output[k].aire, (double)output[k].n.x, (double)output[k].n.y,
								   (double)output[k].n.z, (double)eclair[k]);
			}

			// (06/12/2026) LA GRILLE DES PORTAILS VISIBLES (NK_TRACEUR_GRILLE_PORTAILS=<cote d'une case, m>, avec
			// les portails ; la carte graphique seulement). Le diagnostic des tirages perdus (criteres_bloques.txt, B2)
			// : 99,4 % des rayons d'ombre des portails de P8a sont arretes (un mur, ou dehors le terrain et les arbres)
			// : le choix d'un portail pese son angle solide SANS la visibilite. Ici, par case d'une grille sur la boite
			// des portails (+3 m) : les kGpT portails de plus fort poids au centre, puis la part des rayons qui
			// s'echappent vers le ciel A TRAVERS chacun (5 points de la case x 4 points du portail ; les vitres
			// passent, comme le rayon d'ombre du portail) ; les kGpK meilleurs selon poids x part, avec leur part. Le
			// nuanceur (NK_GRILLE_PORTAILS) tire parmi eux selon PoidsPortail x part au vrai point ; un portail hors
			// liste n'est trouve que par le rebond : jamais de biais.
			constexpr int32 kGpK = 16, kGpT = 32;

			struct PortalGrid {
					float32 mn[3] = {0.f, 0.f, 0.f};
					float32 side = 0.f; ///< 0 : aucune case (le nuanceur garde le tirage d'avant partout)
					int32 n[3] = {0, 0, 0};
					NkVector<int32> idx;	///< ncases x kGpK, -1 : vide (les pleines d'abord)
					NkVector<float32> part; ///< la part du ciel vue a travers le portail depuis la case, 0 a 1
			};

			void GrilleDesPortails(const Scene &g, const NkVector<PortalRect> &po, const char *v, PortalGrid &gp) {
				const NkElapsedTime t0 = NkChrono::Now();
				gp.idx.Clear();
				gp.part.Clear();
				gp.side = 0.f;
				gp.n[0] = gp.n[1] = gp.n[2] = 0;
				// le cote d'une case (m) : chiffres et point decimal (la regle de GrilleDesLampes)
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
					const V3 c[4] = {po[i].c, po[i].c + po[i].U, po[i].c + po[i].V, po[i].c + po[i].U + po[i].V};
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
				const PortalRect *PO = po.Data();
				threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
				auto oneCell = [&](nk_size c) {
					const int32 ix = (int32)(c % (usize)gp.n[0]);
					const int32 iy = (int32)((c / (usize)gp.n[0]) % (usize)gp.n[1]);
					const int32 iz = (int32)(c / ((usize)gp.n[0] * (usize)gp.n[1]));
					const V3 ctr = Mk(gp.mn[0] + ((float32)ix + 0.5f) * side, gp.mn[1] + ((float32)iy + 0.5f) * side,
									  gp.mn[2] + ((float32)iz + 0.5f) * side);
					// 1. les kGpT portails de plus fort poids au centre (PoidsPortail du nuanceur sans la normale du
					// point)
					int32 id[kGpT];
					float32 e[kGpT], vu[kGpT];
					int32 n = 0;
					for (usize i = 0; i < np; ++i) {
						const PortalRect &P = PO[i];
						const V3 dv = P.c + P.U * 0.5f + P.V * 0.5f - ctr;
						const float32 l2 = Max(Dot(dv, dv), 1e-12f);
						const V3 w = dv * (1.f / Root(l2));
						const float32 ei = P.aire * Max(Abs(Dot(P.n, w)), 0.05f) / Max(l2, P.aire);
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
					const V3 pts[5] = {ctr, ctr + Mk(h, h, h), ctr + Mk(h, -h, -h), ctr + Mk(-h, h, -h),
									   ctr + Mk(-h, -h, h)};
					for (int32 k = 0; k < n; ++k) {
						const PortalRect &P = PO[id[k]];
						float32 vis = 0.f;
						for (int32 j = 0; j < 5; ++j)
							for (int32 q = 0; q < 4; ++q) {
								const V3 pq = P.c + P.U * ((q & 1) ? 0.75f : 0.25f) + P.V * ((q & 2) ? 0.75f : 0.25f);
								const V3 dv = pq - pts[j];
								const float32 dl = Root(Max(Dot(dv, dv), 1e-8f));
								const V3 tr = TransmissionSurfaces(g, pts[j], dv * (1.f / dl), 1e6f);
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
				usize pleines = 0, entrees = 0;
				float64 sumShare = 0.0;
				for (usize c = 0; c < nc; ++c) {
					if (gp.idx[c * (usize)kGpK] >= 0)
						++pleines;
					for (int32 k = 0; k < kGpK; ++k)
						if (gp.idx[c * (usize)kGpK + (usize)k] >= 0) {
							++entrees;
							sumShare += (float64)gp.part[c * (usize)kGpK + (usize)k];
						}
				}
				NkPrintfOutput("[traceur] GRILLE DES PORTAILS (guidage des rayons) : %d x %d x %d cases de %.2f m "
							   "(%llu pleines sur %llu), "
							   "%.1f portails par case pleine, part du ciel moyenne %.3f, %.0f ms\n",
							   (int)gp.n[0], (int)gp.n[1], (int)gp.n[2], (float64)side, (unsigned long long)pleines,
							   (unsigned long long)nc, pleines ? (float64)entrees / (float64)pleines : 0.0,
							   entrees ? sumShare / (float64)entrees : 0.0, (NkChrono::Now() - t0).ToMilliseconds());
			}

			// (05/12/2026) LE GUIDAGE DES CHEMINS (NK_TRACEUR_GUIDAGE=<cote d'une case, m>, opt-in ; la carte
			// graphique seulement) : LES CASES. La lumiere des murs interieurs vient surtout du soleil renvoye par les
			// taches au sol (04/12) : le tirage du BSDF les trouve rarement, le debruiteur fait des taches du bruit. La
			// scene et le soleil ne bougent pas pendant un film : le champ de lumiere s'apprend UNE FOIS par
			// preparation, dans le monde. Ici, sur le processeur : les cases (le cote donne, x six orientations de la
			// normale) ou se trouvent des surfaces de la boite du guide, chacune avec kGuR points representatifs tires
			// au prorata de l'aire (reservoir pondere, hachage fixe : deterministe), dans une table hachee (sondage
			// lineaire, kGuSondes essais au plus, comme GuideCase du nuanceur). Les deux faces de chaque triangle (la
			// normale de Surf est tournee vers le rayon arrivant). La carte apprend ensuite la radiance de chaque
			// direction de chaque case (GuApprendre, NkTracerGPU.cpp).
			constexpr int32 kGuR = 4;		// points representatifs par case
			constexpr int32 kGuSondes = 64; // essais au plus dans la table hachee (GuideCase : 64)

			struct GuideCases {
					float32 mn[3] = {0.f, 0.f, 0.f};
					float32 side = 0.f;
					int32 n[3] = {0, 0, 0};
					int32 cap = 0; ///< places de la table (puissance de deux)
					int32 nCases = 0;
					NkVector<int32> k1, k2, ci; ///< la table : les deux cles et l'indice de la case (-1 : vide)
					NkVector<float32> pts;		///< par case, kGuR x (x, y, z, nx, ny, nz)
					NkVector<float32> weights;	///< par case, l'aire deja vue (le reservoir)
					float32 alpha = 0.5f;
					bool mutation = false;
					int32 essais = 8;
					// (06/12/2026) LA FUITE A TRAVERS LES MURS : une case de 0,5 m melait, sous la meme
					// orientation, les points des DEUX faces d'un mur ou d'une dalle (x = 46,05 et 46,15 au mur de P8a
					// : la face arriere de l'autre cote, ses points DANS le mur). Le long de l'axe de son orientation,
					// la case est donc coupee en `fin` tranches (cote / fin = 6,25 cm a 0,5 m : plus mince qu'un mur) ;
					// les deux faces tombent dans deux cases. NK_TRACEUR_GUIDAGE_FUITE=1 : la cle d'avant (fin = 1), la
					// contre-epreuve ; le nuanceur suit (NK_GUIDAGE_FIN, Compiler de NkTracerGPU.cpp, lit la meme
					// variable).
					int32 end = 8;
			};

			inline uint32 GuideHache(int32 ix, int32 iy, int32 iz, int32 cl) {
				return ((uint32)ix * 73856093u) ^ ((uint32)iy * 19349663u) ^ ((uint32)iz * 83492791u) ^
					   ((uint32)cl * 2654435761u);
			}

			// la classe de la normale : l'axe dominant et son signe (0 +x, 1 -x, 2 +y, 3 -y, 4 +z, 5 -z), comme
			// GuideCase
			inline int32 GuideClasse(V3 n) {
				const float32 ax = n.x < 0.f ? -n.x : n.x;
				const float32 ay = n.y < 0.f ? -n.y : n.y;
				const float32 az = n.z < 0.f ? -n.z : n.z;
				if (ax >= ay && ax >= az)
					return n.x >= 0.f ? 0 : 1;
				if (ay >= az)
					return n.y >= 0.f ? 2 : 3;
				return n.z >= 0.f ? 4 : 5;
			}

			// un reel lu dans une variable (signe, chiffres, point decimal ; tout autre caractere separe) ; avance `s`
			bool GuideReal(const char *&s, float32 &v) {
				while (*s && !((*s >= '0' && *s <= '9') || *s == '-' || *s == '.'))
					++s;
				if (!*s)
					return false;
				float32 signe = 1.f;
				if (*s == '-') {
					signe = -1.f;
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
				v = signe * x;
				return chiffre;
			}

			inline float32 GuideRandom(uint64 h) {
				return (float32)(Blend(h) >> 40) * (1.f / 16777216.f);
			}

			// les cases du guide ; faux sans la variable ou sans surface dans la boite (aucun guide)
			bool GuideBuild(const Scene &g, GuideCases &gu) {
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
				bool boite = false;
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
						boite = true;
					}
				}
				if (!boite && g.s.sources.Size() > 0u) {
					for (usize i = 0u; i < g.s.sources.Size(); ++i)
						for (int32 a = 0; a < 3; ++a) {
							bmn[a] = Min(bmn[a], g.s.sources[i].p[a] - 1.5f);
							bmx[a] = Max(bmx[a], g.s.sources[i].p[a] + 1.5f);
						}
					boite = true;
				}
				const usize nt = g.tris.Size();
				if (!boite) {
					for (usize i = 0u; i < nt; ++i) {
						const Triangle &t = g.tris[i];
						const V3 q[3] = {t.v0, t.v0 + t.e1, t.v0 + t.e2};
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
				int32 refusees = 0;
				bool deborde = true;
				for (int32 attempt = 0; attempt < 6 && deborde; ++attempt) {
					deborde = false;
					refusees = 0;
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
						const Triangle &t = g.tris[i];
						if (t.mat >= 0 && (usize)t.mat < g.s.mats.Size() && g.s.mats[(usize)t.mat].transmission > 0.5f)
							continue; // une vitre : jamais un sommet guide
						const V3 c = t.v0 + (t.e1 + t.e2) * (1.f / 3.f);
						if (c.x < bmn[0] - side || c.y < bmn[1] - side || c.z < bmn[2] - side || c.x > bmx[0] + side ||
							c.y > bmx[1] + side || c.z > bmx[2] + side)
							continue;
						const V3 cr = Cross(t.e1, t.e2);
						const float32 aire2 = Root(Dot(cr, cr));
						if (!(aire2 > 0.f))
							continue;
						const float32 aire = 0.5f * aire2;
						const V3 nt3 = cr * (1.f / aire2);
						const uint64 ht = Blend((uint64)i * 0x9E3779B97F4A7C15ULL + 1u);
						int32 np = 1;
						float32 wpt = aire;
						if (aire < pas2) {
							// un petit triangle : un point avec la probabilite aire / pas2, de poids pas2 (l'aire
							// comptee reste juste)
							if (GuideRandom(ht) * pas2 >= aire)
								continue;
							wpt = pas2;
						} else {
							const float32 q = aire / pas2;
							np = q > 65536.f ? 65536 : (int32)math::NkCeil(q);
							wpt = aire / (float32)np;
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
							const V3 p = t.v0 + t.e1 * a1 + t.e2 * a2;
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
								const V3 nn = sg == 0 ? nt3 : nt3 * -1.f;
								const int32 cl = GuideClasse(nn);
								// le long de l'axe de l'orientation, l'indice fin (cote / fin) : voir GuideCases::fin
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
								int32 pl = (int32)(GuideHache(jx, jy, jz, cl) & (uint32)(gu.cap - 1));
								int32 cas = -1;
								int32 e = 0;
								for (; e < kGuSondes; ++e) {
									if (gu.ci[(usize)pl] < 0)
										break;
									if (gu.k1[(usize)pl] == c1 && gu.k2[(usize)pl] == c2) {
										cas = gu.ci[(usize)pl];
										break;
									}
									pl = (pl + 1) & (gu.cap - 1);
								}
								if (cas < 0) {
									if (e >= kGuSondes) {
										++refusees;
										continue;
									}
									if (gu.nCases >= casesMax) {
										deborde = true;
										break;
									}
									cas = gu.nCases;
									++gu.nCases;
									gu.k1[(usize)pl] = c1;
									gu.k2[(usize)pl] = c2;
									gu.ci[(usize)pl] = cas;
									for (int32 r = 0; r < kGuR * 6; ++r)
										gu.pts.PushBack(0.f);
									gu.weights.PushBack(0.f);
								}
								// le reservoir pondere : chaque place prend le point avec la probabilite (son aire) /
								// (l'aire vue)
								gu.weights[(usize)cas] += wpt;
								const float32 W = gu.weights[(usize)cas];
								for (int32 r = 0; r < kGuR; ++r) {
									if (GuideRandom(hk * 31u + (uint64)(sg * kGuR + r) + 7u) * W < wpt) {
										float32 *q = &gu.pts[((usize)cas * (usize)kGuR + (usize)r) * 6u];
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
							   (double)bmx[2], (int)gu.cap, (int)refusees, (double)gu.alpha, (int)gu.essais,
							   gu.mutation ? " -- MUTATION : la densite du BSDF seule" : "", (int)gu.end,
							   (NkChrono::Now() - t0).ToMilliseconds());
				return !deborde && gu.nCases > 0;
			}
		} // namespace

		bool NkTcEmpaqueter(NkTcPacket &p) {
			Scene &g = G();
			if (!g.isReady)
				return false;
			p.scene.Clear();
			p.cartes.Clear();
			// (20/11/2026) G6 : LA TAILLE RESERVEE D'AVANCE (listes\critere_g6_envoi.txt). La maison
			// assemblee pousse 315 M flottants (1,26 Go) : sans reserve, le vecteur doublait une vingtaine de fois
			// (~2,5 Go recopies, des pages neuves a chaque fois : 4 a 7 s). Une borne SUPERIEURE de chaque table
			// ci-dessous (alignements compris, 3 vec4 au plus chacun) ; une table plus grande que prevu retomberait sur
			// le doublement, jamais sur une faute. NK_EMPAQUETER_SANS_RESERVE=1 : le chemin d'avant (la
			// contre-epreuve).
			const NkElapsedTime tE00 = NkChrono::Now();
			// (05/12/2026) LES CASES DU GUIDE (GuideBuild ; sans NK_TRACEUR_GUIDAGE : rien, le paquet d'avant)
			GuideCases gu;
			const bool guide = GuideBuild(g, gu);
			usize reserveScene = 0u, reserveTexels = 0u;
			if (!env::GetEnvVar("NK_EMPAQUETER_SANS_RESERVE")) {
				const usize nm = g.s.mats.Size();
				usize v4 = 2u * g.noeuds.Size() + 4u * g.order.Size() + 2u * (g.s.N.Size() / 3u) + 4u * nm +
						   4u * g.s.sources.Size() +
						   (usize)(g.s.cielW > 0 ? g.s.cielW : 0) * (usize)(g.s.cielH > 0 ? g.s.cielH : 0) + nm +
						   (1u + nm + 4u) + g.cobj.Size() + 8u * 4u + 16u;
				if (env::GetEnvVar("NK_TRACEUR_PORTAILS"))
					v4 += 4u * 128u + 4u; // la table des portails
				if (g.grille)
					v4 += 2u + g.grIdx.Size() / 2u + 4u; // (04/12/2026) la grille des lampes
				if (guide)								 // (05/12/2026) l'en-tete, la table, les points, les cumuls
					v4 += 4u + (usize)gu.cap + (usize)gu.nCases * (usize)(2 * kGuR + 1 + 128) + 4u;
				usize texels = 8u;
				for (int32 c = 0; c < NK_MaterialClass_Count; ++c)
					if (g.cartes[c].w > 0)
						texels += (usize)g.cartes[c].w * (usize)g.cartes[c].h;
				for (usize k = 0; k < g.cobj.Size(); ++k)
					texels += (usize)g.cobj[k].w * (usize)g.cobj[k].h + 4u;
				reserveScene = v4 * 4u;
				reserveTexels = texels;
				p.scene.Reserve(reserveScene);
				p.cartes.Reserve(reserveTexels);
			}
			auto pousse = [&](float32 a, float32 b, float32 c, float32 d) {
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
					pousse(0.f, 0.f, 0.f, 0.f);
			};
			// G6 : le chrono de chaque table (le temoin EMBALLAGE plus bas)
			const NkElapsedTime tE0 = NkChrono::Now();
			// noeuds : (min, g), (max, nb) ; les indices tiennent dans un flottant (< 2^24)
			p.offNoeuds = 0;
			for (usize i = 0; i < g.noeuds.Size(); ++i) {
				const Node &n = g.noeuds[i];
				pousse(n.mn[0], n.mn[1], n.mn[2], NkTcBits(n.g)); // (13/11) au bit pres (NkTcBits)
				pousse(n.mx[0], n.mx[1], n.mx[2], (float32)n.nb);
			}
			// (13/11) NK_TRACEUR_REMPLISSAGE=<n> : n vec4 vides avant les triangles -- le banc des grandes scenes :
			// tous les decalages qui suivent depassent 2^24 sans fabriquer des millions de triangles
			if (const char *rv = env::GetEnvVar("NK_TRACEUR_REMPLISSAGE")) {
				int64 nr = 0;
				for (const char *c = rv; *c >= '0' && *c <= '9'; ++c)
					nr = nr * 10 + (int64)(*c - '0');
				for (int64 k = 0; k < nr; ++k)
					pousse(0.f, 0.f, 0.f, 0.f);
				NkPrintfOutput("[traceur-gpu] REMPLISSAGE de banc : %lld vec4 avant les triangles\n", (long long)nr);
			}
			const NkElapsedTime tE1 = NkChrono::Now();
			// triangles DANS L'ORDRE DES FEUILLES : (v0, mat), (e1, i0), (e2, i1), (i2, -, -, -)
			aligner();
			p.offTris = (int32)(p.scene.Size() / 4);
			for (usize i = 0; i < g.order.Size(); ++i) {
				const Triangle &t = g.tris[g.order[i]];
				pousse(t.v0.x, t.v0.y, t.v0.z, (float32)t.mat);
				pousse(t.e1.x, t.e1.y, t.e1.z, NkTcBits((int32)t.i0)); // (13/11) au bit pres : 20 M sommets > 2^24
				pousse(t.e2.x, t.e2.y, t.e2.z, NkTcBits((int32)t.i1));
				pousse(NkTcBits((int32)t.i2), 0.f, 0.f, 0.f);
			}
			const NkElapsedTime tE2 = NkChrono::Now();
			// sommets : (normale, u), (v, -, -, -)
			aligner();
			p.offSommets = (int32)(p.scene.Size() / 4);
			const usize nv = g.s.N.Size() / 3;
			for (usize i = 0; i < nv; ++i) {
				pousse(g.s.N[i * 3], g.s.N[i * 3 + 1], g.s.N[i * 3 + 2], g.s.UV[i * 2]);
				pousse(g.s.UV[i * 2 + 1], 0.f, 0.f, 0.f);
			}
			const NkElapsedTime tE3a = NkChrono::Now();
			// matieres : (couleur, rugosite), (metal, transmission, emission, classe), (tuile, couleur propre, -, -),
			// (moyenne de la carte, -)
			aligner();
			p.offMats = (int32)(p.scene.Size() / 4);
			int32 nVitresMinces = 0; // (05/12/2026)
			for (usize i = 0; i < g.s.mats.Size(); ++i) {
				const NkScMateriau &m = g.s.mats[i];
				const bool map = m.classe >= 0 && m.classe < NK_MaterialClass_Count && g.cartes[m.classe].w > 0;
				pousse(m.color[0], m.color[1], m.color[2], m.rugosite);
				pousse(m.metal, m.transmission, m.emission, map ? (float32)m.classe : -1.f);
				pousse(m.tile, map && NkMatiereDe(m.classe).ownColor ? 1.f : 0.f, m.lustre,
					   m.lustreRug); // (10/11) z, w : le lustre
				// (02/12/2026) .w : l'indice du dielectrique (traceur_chemins.comp.nksl, gIndice) ; 0
				// (le defaut) : le verre, 1,5, le paquet d'avant au bit pres. (v d'avant, gardee : .w = 0 toujours.)
				// (05/12/2026) LA VITRE MINCE (NkTcVitreMince, option) : .w NEGATIF pour une matiere a
				// transmission dont la bibliotheque dit « vitre_mince » ; |w| est l'indice (1,5 par defaut). Le
				// nuanceur d'avant lit un indice negatif comme 0 (le verre, 1,5) : sans NK_VITRE_MINCE, rien ne change.
				// Sans l'option : le paquet d'avant au bit pres.
				float32 iw = m.indice;
				if (NkTcVitreMince() && m.vitreMince > 0.5f && m.transmission > 0.5f) {
					iw = -(m.indice > 0.5f ? m.indice : 1.5f);
					++nVitresMinces;
				}
				if (map)
					pousse(g.cartes[m.classe].moy[0], g.cartes[m.classe].moy[1], g.cartes[m.classe].moy[2], iw);
				else
					pousse(1.f, 1.f, 1.f, iw);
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
				pousse(q.p[0], q.p[1], q.p[2], (float32)q.type);
				pousse(q.dir[0], q.dir[1], q.dir[2], q.cosExt);
				pousse(q.color[0], q.color[1], q.color[2], q.intensite);
				pousse(q.radius, q.puissance, g.cdfSources[i], 0.f);
			}
			p.totalPower = g.totalPower;
			const NkElapsedTime tE3 = NkChrono::Now();
			// cartes : RGBA8 empaquete (r en poids faible)
			for (int32 c = 0; c < NK_MaterialClass_Count; ++c) {
				p.mapOff[c] = -1;
				p.mapW[c] = 0;
				p.mapH[c] = 0;
				const Map &k = g.cartes[c];
				if (k.w <= 0)
					continue;
				p.mapOff[c] = (int32)p.cartes.Size();
				p.mapW[c] = k.w;
				p.mapH[c] = k.h;
				const usize n = (usize)k.w * (usize)k.h;
				for (usize i = 0; i < n; ++i)
					p.cartes.PushBack((uint32)k.rgb[i * 3] | ((uint32)k.rgb[i * 3 + 1] << 8) |
									  ((uint32)k.rgb[i * 3 + 2] << 16));
			}
			if (p.cartes.Empty())
				p.cartes.PushBack(0u);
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
					pousse(g.s.cielTable[i * 3], g.s.cielTable[i * 3 + 1], g.s.cielTable[i * 3 + 2], 0.f);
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
					pousse(v ? m.vernis : 0.f, Max(m.vernisRug, 0.03f), v ? m.paillettes : 0.f,
						   NkCpFlakeSize(m.paillettesDensite));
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
					pousse(v ? m.absorption[0] : 0.f, v ? m.absorption[1] : 0.f, v ? m.absorption[2] : 0.f, 0.f);
				}
			}
			// (11/11/2026, nkcraft-arbres) LES CARTES D'OBJET, LE MASQUE ET LA FEUILLE MINCE : une table a la suite,
			// lue par le nuanceur par P.cartes[15].w (0 dans les executables d'avant : rien de neuf) --
			//   [offObjet]              (nombre de matieres, nombre de cartes, decalage des descripteurs, -)
			//   [offObjet + 1 + mat]    (carte, seuil d'alpha, translucide, normale + 1) ; carte = -1 : aucune ;
			//                           normale + 1 = 0 : aucune (13/11, les photos CC0)
			//   [descripteurs + i]      (decalage des texels dans `cartes`, largeur, hauteur, alpha = rugosite ? 1 : 0)
			// Les texels : RGBA8 empaquete (r en poids faible, alpha en poids fort), a la suite des cartes des classes.
			// Table posee SEULEMENT si une matiere s'en sert : les scenes d'avant gardent leur paquet au mot pres.
			p.offObjet = 0;
			bool objet = false;
			for (usize i = 0; i < g.s.mats.Size(); ++i)
				if ((i < g.mapOf.Size() && g.mapOf[i] >= 0) || (i < g.normalOf.Size() && g.normalOf[i] >= 0) ||
					g.s.mats[i].translucide > 0.f || g.s.mats[i].mask > 0.f)
					objet = true;
			if (objet) {
				aligner();
				p.offObjet = (int32)(p.scene.Size() / 4);
				const int32 nm = (int32)g.s.mats.Size(), nc = (int32)g.cobj.Size();
				const int32 offDesc = (p.offObjet + 1 + nm + 3) / 4 * 4;  // aligne (voir aligner)
				pousse((float32)nm, (float32)nc, NkTcBits(offDesc), 0.f); // (13/11) offDesc au bit pres
				for (int32 i = 0; i < nm; ++i) {
					const NkScMateriau &m = g.s.mats[(usize)i];
					const int32 ic = (usize)i < g.mapOf.Size() ? g.mapOf[(usize)i] : -1;
					const int32 inr = (usize)i < g.normalOf.Size() ? g.normalOf[(usize)i] : -1;
					const bool v = m.transmission <= 0.5f;
					// (13/11) .w : la carte NORMALE d'une photo + 1 (0 : aucune -- le zero des paquets d'avant)
					pousse((float32)ic, ic >= 0 ? m.mask : 0.f, v ? Max(0.f, Min(1.f, m.translucide)) : 0.f,
						   (float32)(inr + 1));
				}
				if (p.cartes.Size() == 1 && p.cartes[0] == 0u) {
					bool noClass = true;
					for (int32 c = 0; c < NK_MaterialClass_Count; ++c)
						if (p.mapOff[c] >= 0)
							noClass = false;
					if (noClass)
						p.cartes.Clear(); // le mot de remplissage n'a plus lieu d'etre
				}
				aligner(); // les descripteurs commencent en offDesc
				for (int32 k = 0; k < nc; ++k) {
					while (p.cartes.Size() % 4u != 0u)
						p.cartes.PushBack(0u); // le debut des texels, exact en flottant au-dela de 2^24 (multiple de 4)
					const ObjectMap &co = g.cobj[(usize)k];
					// (13/11) .w > 0 : une PHOTO -- les UV divisees par .w (metres par repetition) et l'alpha de la
					// couleur est la RUGOSITE, pas un masque ; 0 : la carte d'objet d'avant
					pousse(NkTcBits((int32)p.cartes.Size()), (float32)co.w, (float32)co.h,
						   co.scale); // (13/11) au bit pres
					const usize n = (usize)co.w * (usize)co.h;
					for (usize i = 0; i < n; ++i)
						p.cartes.PushBack((uint32)co.rgba[i * 4] | ((uint32)co.rgba[i * 4 + 1] << 8) |
										  ((uint32)co.rgba[i * 4 + 2] << 16) | ((uint32)co.rgba[i * 4 + 3] << 24));
				}
				if (p.cartes.Empty())
					p.cartes.PushBack(0u);
			}
			// (20/11/2026) LES PORTAILS DE LUMIERE (NK_TRACEUR_PORTAILS=1, opt-in) : la table a la suite
			// (voir PortailsDeLaScene) ; sans la variable, ni table ni definition NK_PORTAILS : le paquet et le
			// nuanceur d'avant
			p.offPortails = 0;
			p.nPortails = 0;
			if (env::GetEnvVar("NK_TRACEUR_PORTAILS")) {
				NkVector<PortalRect> po;
				PortailsDeLaScene(g, po);
				if (!po.Empty()) {
					aligner();
					p.offPortails = (int32)(p.scene.Size() / 4);
					p.nPortails = (int32)po.Size();
					for (usize k = 0u; k < po.Size(); ++k) {
						const PortalRect &P = po[k];
						pousse(P.c.x, P.c.y, P.c.z, P.aire);
						pousse(P.U.x, P.U.y, P.U.z, Dot(P.U, P.U));
						pousse(P.V.x, P.V.y, P.V.z, Dot(P.V, P.V));
						pousse(P.n.x, P.n.y, P.n.z, 0.f);
					}
					// (06/12/2026) LES TACHES DE SOLEIL (TachesDeLaScene ; NK_TRACEUR_TACHES=1) : juste apres les
					// portails, un en-tete (nombre, -, -, -) puis 4 vec4 par tache comme un portail, l'eclairement en
					// .w du 4e ; NkTracerGPU.cpp definit NK_TACHES avec la meme condition. Sans la variable : rien, le
					// paquet d'avant.
					const char *ta = env::GetEnvVar("NK_TRACEUR_TACHES");
					if (ta && ta[0] == '1') {
						NkVector<PortalRect> tt;
						NkVector<float32> te;
						TachesDeLaScene(g, po, tt, te);
						pousse((float32)tt.Size(), 0.f, 0.f, 0.f);
						for (usize k = 0u; k < tt.Size(); ++k) {
							const PortalRect &T = tt[k];
							pousse(T.c.x, T.c.y, T.c.z, T.aire);
							pousse(T.U.x, T.U.y, T.U.z, Dot(T.U, T.U));
							pousse(T.V.x, T.V.y, T.V.z, Dot(T.V, T.V));
							pousse(T.n.x, T.n.y, T.n.z, te[k]);
						}
					}
					// (06/12/2026) LA GRILLE DES PORTAILS VISIBLES (GrilleDesPortails ; NK_TRACEUR_GRILLE_PORTAILS=
					// <cote>) : juste apres les taches (ou les portails), (min, cote), (nx, ny, nz, -), puis par case 8
					// vec4 (indice en bits, part) x 2 ; NkTracerGPU.cpp definit NK_GRILLE_PORTAILS avec la meme
					// condition. Une grille vide (cote 0) laisse le nuanceur au tirage d'avant. Sans la variable :
					// rien, le paquet d'avant.
					const char *gpv = env::GetEnvVar("NK_TRACEUR_GRILLE_PORTAILS");
					if (gpv && gpv[0] && !(gpv[0] == '0' && gpv[1] == 0)) {
						PortalGrid gp;
						GrilleDesPortails(g, po, gpv, gp);
						pousse(gp.mn[0], gp.mn[1], gp.mn[2], gp.side);
						pousse((float32)gp.n[0], (float32)gp.n[1], (float32)gp.n[2], 0.f);
						for (usize k = 0u; k + 1u < gp.idx.Size(); k += 2u)
							pousse(NkTcBits(gp.idx[k]), gp.part[k], NkTcBits(gp.idx[k + 1u]), gp.part[k + 1u]);
					}
				}
			}
			// (04/12/2026) LA GRILLE DES LAMPES (GrilleDesLampes ; sans NK_TRACEUR_GRILLE_LAMPES : ni table ni
			// definition NK_GRILLE_LAMPES, le paquet d'avant au mot pres)
			p.offGrille = 0;
			if (g.grille) {
				aligner();
				p.offGrille = (int32)(p.scene.Size() / 4);
				pousse(g.grMin[0], g.grMin[1], g.grMin[2], g.grCase);
				pousse((float32)g.grN[0], (float32)g.grN[1], (float32)g.grN[2],
					   g.grilleMutation ? -g.grAlpha : g.grAlpha);
				const usize nk = g.grIdx.Size();
				for (usize k = 0u; k + 1u < nk; k += 2u)
					pousse(NkTcBits(g.grIdx[k]), g.grCdf[k], NkTcBits(g.grIdx[k + 1u]), g.grCdf[k + 1u]);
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
				pousse(gu.mn[0], gu.mn[1], gu.mn[2], gu.side);
				pousse((float32)gu.n[0], (float32)gu.n[1], (float32)gu.n[2], gu.alpha);
				pousse(NkTcBits(gu.cap), NkTcBits(gu.nCases), NkTcBits(offPts), NkTcBits(offCum));
				// le premier mot portait 16 (les bandes, lu par personne) : il porte `fin`, les tranches le
				// long de la normale (GuideCases::fin ; lu par GuideCaseBrute sous NK_GUIDAGE_FIN et par GuideVider)
				pousse(NkTcBits(gu.end), NkTcBits(32), gu.mutation ? 1.f : 0.f, NkTcBits(gu.essais));
				for (int32 k = 0; k < gu.cap; ++k)
					pousse(NkTcBits(gu.k1[(usize)k]), NkTcBits(gu.k2[(usize)k]), NkTcBits(gu.ci[(usize)k]), 0.f);
				for (usize k = 0u; k < (usize)gu.nCases * (usize)kGuR; ++k) {
					const float32 *q = &gu.pts[k * 6u];
					pousse(q[0], q[1], q[2], 1.f);
					pousse(q[3], q[4], q[5], 0.f);
				}
				for (int32 k = 0; k < gu.nCases; ++k)
					pousse(0.f, 0.f, 0.f, 0.f); // l'eclairement appris, a zero avant la premiere iteration
				for (usize k = 0u; k < (usize)gu.nCases * 128u; ++k)
					pousse(0.f, 0.f, 0.f, 0.f);
				p.guideCases = gu.nCases;
				p.guideOffCumuls = offCum;
			}
			// le temoin de la reserve (G6) : la borne doit couvrir le paquet, sinon le vecteur a double
			const NkElapsedTime tE4 = NkChrono::Now();
			NkPrintfOutput("[traceur] EMBALLAGE : %llu flottants pour %llu reserves, %llu texels pour %llu%s ; reserve "
						   "%.0f, noeuds %.0f, "
						   "triangles %.0f, sommets %.0f, matieres et sources %.0f, cartes et le reste %.0f ms\n",
						   (unsigned long long)p.scene.Size(), (unsigned long long)reserveScene,
						   (unsigned long long)p.cartes.Size(), (unsigned long long)reserveTexels,
						   (reserveScene > 0u && (p.scene.Size() > reserveScene || p.cartes.Size() > reserveTexels))
							   ? " : BORNE DEPASSEE"
							   : "",
						   (tE0 - tE00).ToMilliseconds(), (tE1 - tE0).ToMilliseconds(), (tE2 - tE1).ToMilliseconds(),
						   (tE3a - tE2).ToMilliseconds(), (tE3 - tE3a).ToMilliseconds(), (tE4 - tE3).ToMilliseconds());
			return true;
		}

		// (19/11/2026) LES SEULES LUMIERES DU PAQUET : les memes valeurs que NkTcEmpaqueter pour les
		// sources, la table du ciel et l'ambiance, rien d'autre (voir l'en-tete).
		bool NkTcEmpaqueterLumieres(NkTcPacket &p) {
			Scene &g = G();
			if (!g.isReady)
				return false;
			p.scene.Clear();
			p.cartes.Clear();
			const usize nCiel =
				(g.s.cielW > 0 && g.s.cielH > 0 && g.s.cielTable.Size() >= (usize)g.s.cielW * (usize)g.s.cielH * 3u)
					? (usize)g.s.cielW * (usize)g.s.cielH
					: 0u;
			p.scene.Reserve((g.s.sources.Size() * 4u + nCiel) * 4u);
			auto pousse = [&](float32 a, float32 b, float32 c, float32 d) {
				p.scene.PushBack(a);
				p.scene.PushBack(b);
				p.scene.PushBack(c);
				p.scene.PushBack(d);
			};
			p.offSources = 0;
			p.nSources = (int32)g.s.sources.Size();
			for (usize i = 0; i < g.s.sources.Size(); ++i) {
				const NkScSource &q = g.s.sources[i];
				pousse(q.p[0], q.p[1], q.p[2], (float32)q.type);
				pousse(q.dir[0], q.dir[1], q.dir[2], q.cosExt);
				pousse(q.color[0], q.color[1], q.color[2], q.intensite);
				pousse(q.radius, q.puissance, g.cdfSources[i], 0.f);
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
					pousse(g.s.cielTable[i * 3], g.s.cielTable[i * 3 + 1], g.s.cielTable[i * 3 + 2], 0.f);
			}
			return true;
		}

		bool NkTcFinaliserSommes(const NkTcCamera &cam, const NkTcSettings &r, const char *png, const float32 *o4,
								 int32 spp, float64 msRender, uint64 rays, NkTcStats *stats) {
			if (!G().isReady || !o4)
				return false;
			const usize n = (usize)cam.L * (usize)cam.H;
			Buffers tb;
			InitTampons(tb, cam.L, cam.H);
			for (usize i = 0; i < n; ++i) {
				for (int32 k = 0; k < 3; ++k) {
					tb.sum[i * 3 + (usize)k] = o4[i * 4 + (usize)k];
					tb.alb[i * 3 + (usize)k] = o4[(n + i) * 4 + (usize)k];
					tb.nrm[i * 3 + (usize)k] = o4[(2 * n + i) * 4 + (usize)k];
				}
				tb.z[i] = o4[(3 * n + i) * 4];
				tb.lum2[i] = o4[(3 * n + i) * 4 + 1];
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
			gNoeuds = 0;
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

		void NkTcOublierHistorique() {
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
		int32 NkTcBancTemporel() {
			auto texture = [](V3 X) -> float32 {
				// Texture de la scène d'essai.
				return 1.f + 0.5f * math::NkSin(4.f * X.x) * math::NkSin(4.f * X.z);
			};
			// le premier impact d'un rayon : le plateau (x 0,4..1,0 ; z -0,3..0,3 ; y 0,5) si `plateau`, sinon le sol
			auto impact = [](V3 o, V3 d, bool plateau, float32 &t, bool &onPlateau) -> bool {
				onPlateau = false;
				if (d.y >= -1e-6f)
					return false;
				if (plateau) {
					const float32 tp = (0.5f - o.y) / d.y;
					const V3 P = o + d * tp;
					if (tp > 0.f && P.x >= 0.4f && P.x <= 1.f && P.z >= -0.3f && P.z <= 0.3f) {
						t = tp;
						onPlateau = true;
						return true;
					}
				}
				t = -o.y / d.y;
				return t > 0.f;
			};
			auto fill = [&](const NkTcCamera &cam, bool plateau, Buffers &tb) {
				InitTampons(tb, cam.L, cam.H);
				const CameraFrame c = Repere(cam);
				const float32 nbE = 4.f; // quatre echantillons « parfaits » par pixel
				for (int32 y = 0; y < cam.H; ++y)
					for (int32 x = 0; x < cam.L; ++x) {
						const usize i = (usize)y * (usize)cam.L + (usize)x;
						const V3 d = PixelRadius(c, (float32)x, (float32)y);
						float32 t = 0.f;
						bool overP = false;
						tb.nb[i] = nbE;
						if (!impact(c.oeil, d, plateau, t, overP)) {
							tb.z[i] = 1e4f * nbE;
							continue;
						}
						const float32 f = overP ? 3.f : texture(c.oeil + d * t);
						for (int32 k = 0; k < 3; ++k) {
							tb.sum[i * 3 + (usize)k] = f * nbE;
							tb.alb[i * 3 + (usize)k] = 0.5f * nbE;
						}
						tb.nrm[i * 3 + 1] = nbE;
						tb.z[i] = t * nbE;
						tb.lum2[i] = f * f * nbE;
					}
				tb.spp = 4;
			};
			NkTcCamera a, b;
			a.L = b.L = 200;
			a.H = b.H = 150;
			a.focaleMM = b.focaleMM = 35.f;
			a.oeil[0] = 0.f, a.oeil[1] = 3.f, a.oeil[2] = 4.f;
			a.target[0] = 0.4f, a.target[1] = 0.f, a.target[2] = 0.f;
			b.oeil[0] = 0.3f, b.oeil[1] = 3.f, b.oeil[2] = 3.85f;
			b.target[0] = 0.6f, b.target[1] = 0.f, b.target[2] = 0.f;
			Buffers ha, cb;
			fill(a, true, ha);
			fill(b, false, cb);
			const Buffers before = cb;
			static const char *sMut = env::GetEnvVar("NK_TRACEUR_TEMPOREL_MUTATION");
			const bool mutation = sMut && sMut[0] == '1';
			const TemporalSummary bil = BlendHistory(b, ha, a, 0.8f, mutation, cb);
			// le verdict, pixel par pixel de B
			const CameraFrame rb = Repere(b), ra = Repere(a);
			float64 deviation = 0.0;
			int32 nRecus = 0, nCommuns = 0, nCommunsRecus = 0, nCachesRecus = 0, nCaches = 0;
			for (int32 y = 0; y < b.H; ++y)
				for (int32 x = 0; x < b.L; ++x) {
					const usize i = (usize)y * (usize)b.L + (usize)x;
					const V3 d = PixelRadius(rb, (float32)x, (float32)y);
					float32 t = 0.f;
					bool overP = false;
					if (!impact(rb.oeil, d, false, t, overP))
						continue;
					const V3 X = rb.oeil + d * t;
					// vu par A ? dans son champ, et le plateau devant ?
					const V3 v = X - ra.oeil;
					const float32 zf = Dot(v, ra.fw);
					const float32 u = Dot(v, ra.rt) / (zf * ra.th * ra.asp), w = Dot(v, ra.up) / (zf * ra.th);
					const bool insideA = zf > 0.f && u > -0.98f && u < 0.98f && w > -0.98f && w < 0.98f;
					float32 ta = 0.f;
					bool cacheA = false;
					(void)impact(ra.oeil, Norm(v), true, ta, cacheA);
					const float32 recu = cb.nb[i] - before.nb[i];
					if (insideA && cacheA) {
						// une marge de DEUX pixels de A autour du bord du plateau : le filtre bilineaire porte a un
						// pixel, l'arrondi de la reprojection a un de plus. (17/11, 1re course : marge d'un pixel, 3 cm
						// : 3 pixels sur 161 de ce liseré recevaient leur voisin du sol, a moins d'un pixel du bord.)
						const float32 marge = 2.f * (2.f * ra.th / (float32)a.H) * ta;
						const V3 P = ra.oeil + Norm(v) * ta;
						if (P.x > 0.4f + marge && P.x < 1.f - marge && P.z > -0.3f + marge && P.z < 0.3f - marge) {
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

		// =====================================================================
		//  LE BANC DE JUSTESSE (sans scene externe)
		// =====================================================================
		namespace {
			// sphere (icosaedre subdivise) de rayon R au centre c, normales sortantes
			void AddSphere(NkScArchviz &s, const float32 *c, float32 R, int32 mat, int32 subdiv) {
				const float32 t = (1.f + math::NkSqrt(5.f)) * 0.5f;
				NkVector<V3> v;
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
						const V3 n = v[(usize)f[i + (usize)k]];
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
			float32 CenterMean(const Buffers &tb, int32 L, int32 H) {
				float64 s = 0.0;
				int32 n = 0;
				for (int32 y = H * 2 / 5; y < H * 3 / 5; ++y)
					for (int32 x = L * 2 / 5; x < L * 3 / 5; ++x) {
						const usize p = (usize)y * (usize)L + (usize)x;
						s += Lum(Mk(tb.sum[p * 3], tb.sum[p * 3 + 1], tb.sum[p * 3 + 2])) / (float32)tb.spp;
						++n;
					}
				return (float32)(s / (float64)(n > 0 ? n : 1));
			}

			float32 Furnace(bool verre, bool mutation, int32 spp) {
				Scene &g = G();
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
				g.mutationBanc = mutation;
				PrepareInternal(g, nullptr);
				NkTcCamera cam;
				cam.oeil[0] = 0.f;
				cam.oeil[1] = 0.f;
				cam.oeil[2] = 4.f;
				cam.target[0] = cam.target[1] = cam.target[2] = 0.f;
				cam.focaleMM = 50.f;
				cam.L = cam.H = 64;
				NkTcSettings r;
				r.ecretage = 1e9f;
				r.rebonds = 32;
				Buffers tb;
				InitTampons(tb, cam.L, cam.H);
				uint64 ry = 0;
				Passe(g, cam, r, tb, spp, 7, ry);
				g.mutationBanc = false;
				return CenterMean(tb, cam.L, cam.H);
			}

			// (10/11/2026) FOUR BLANC DU VERNIS : la sphere lambertienne BLANCHE vernie (poids `vernis`, paillettes
			// `paill`) sous le ciel uniforme ; la moyenne sur presque tout le disque (les bords portent le
			// Fresnel). Une base blanche rend deja presque tout : le vernis n'a rien a ajouter s'il retire a
			// la base ce qu'il renvoie, et tout son albedo (~0,05) s'il ne le retire pas.
			float32 FurnaceVernis(float32 vernis, float32 paill, bool mutation, int32 spp) {
				Scene &g = G();
				NkScArchviz s;
				NkScMateriau m;
				m.color[0] = m.color[1] = m.color[2] = 1.f;
				m.rugosite = 1.f;
				m.vernis = vernis;
				m.vernisRug = 0.03f;
				m.paillettes = paill;
				m.paillettesDensite =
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
				cam.oeil[0] = 0.f;
				cam.oeil[1] = 0.f;
				cam.oeil[2] = 4.f;
				cam.target[0] = cam.target[1] = cam.target[2] = 0.f;
				cam.focaleMM = 50.f; // demi-angle vertical : tan = 0,36 ; la sphere : tan = 0,258 -> 22,9 px
				cam.L = cam.H = 64;
				NkTcSettings r;
				r.ecretage = 1e9f;
				r.rebonds = 32;
				Buffers tb;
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
						som += Lum(Mk(tb.sum[p * 3], tb.sum[p * 3 + 1], tb.sum[p * 3 + 2])) / (float32)tb.spp;
						++n;
					}
				return (float32)(som / (float64)(n > 0 ? n : 1));
			}

			// (10/11/2026) LE MODE ARGILE : la sphere d'une matiere sous le ciel uniforme ET une source ponctuelle ;
			// les sommes de l'image (L x H x 3) dans `out`
			void SphereArgile(const NkScMateriau &m, bool argile, NkVector<float32> &out) {
				Scene &g = G();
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
				cam.oeil[0] = 0.f;
				cam.oeil[1] = 0.5f;
				cam.oeil[2] = 4.f;
				cam.target[0] = cam.target[1] = cam.target[2] = 0.f;
				cam.focaleMM = 50.f;
				cam.L = cam.H = 32;
				NkTcSettings r;
				r.ecretage = 1e9f;
				r.rebonds = 4;
				r.argile = argile;
				Buffers tb;
				InitTampons(tb, cam.L, cam.H);
				uint64 ry = 0;
				Passe(g, cam, r, tb, 16, 13, ry);
				out = tb.sum;
			}

			float32 PointOnPlane(int32 spp) {
				// plan lambertien (albedo 0,5) a y = 0, source ponctuelle P = 1 a h = 2 m : E = P/(4 pi h^2)
				Scene &g = G();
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
				cam.oeil[0] = 0.f;
				cam.oeil[1] = 1.f;
				cam.oeil[2] = 0.001f;
				cam.target[0] = 0.f;
				cam.target[1] = 0.f;
				cam.target[2] = 0.f;
				cam.focaleMM = 400.f; // tout petit champ : le pixel central voit le pied de la source
				cam.L = cam.H = 16;
				NkTcSettings r;
				r.rebonds = 1;
				r.ecretage = 1e9f;
				Buffers tb;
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
			float32 FurnaceCase(const NkScMateriau &m, bool creux, int32 rebonds, bool mutation, int32 spp) {
				Scene &g = G();
				NkScArchviz s;
				s.mats.PushBack(m);
				if (creux) {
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
				g.mutationBanc = mutation;
				PrepareInternal(g, nullptr);
				NkTcCamera cam;
				cam.oeil[0] = 0.f;
				cam.oeil[1] = 0.f;
				cam.oeil[2] = 4.f;
				cam.target[0] = cam.target[1] = cam.target[2] = 0.f;
				cam.focaleMM = 50.f;
				cam.L = cam.H = 64;
				NkTcSettings r;
				r.ecretage = 1e9f;
				r.regulariser = false;
				r.rebonds = rebonds;
				Buffers tb;
				InitTampons(tb, cam.L, cam.H);
				uint64 ry = 0;
				Passe(g, cam, r, tb, spp, 7, ry);
				g.mutationBanc = false;
				return CenterMean(tb, cam.L, cam.H);
			}

			// Rend le nombre d'echecs. Criteres, ecrits avant la mesure : (a) aucun cas sans absorption ne depasse 1,01
			// ; (b) de 8 a 24 puis 64 rebonds la radiance ne baisse pas (a 0,005 pres, meme graine) ; (c) le diffus
			// d'albedo 0,8 seul rend 0,8 a 4 % (la couche speculaire dielectrique). Contre-epreuve
			// NK_FOUR_BLANC_MUTATION=1 : Lambert sans 1/pi (mutationBanc), les cas diffus doivent depasser 1,01 et le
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
					m.paillettesDensite = NkCpDensityFromSize(0.02f);
					const float32 seule = FurnaceCase(m, false, 24, mutation, 64);
					float32 v[3] = {0.f, 0.f, 0.f};
					for (int32 i = 0; i < 3; ++i)
						v[i] = FurnaceCase(m, true, bounces[i], mutation,
										   256); // 256 : a 64, quelques chemins longs du vernis (lobe etroit) portaient
												 // 4 % a eux seuls (1,042 ; 1,004 a 256)
					const bool noGain = seule >= k.minimum && v[2] >= k.minimum && seule <= 1.01f && v[0] <= 1.01f &&
										v[1] <= 1.01f && v[2] <= 1.01f;
					const bool rising = v[1] >= v[0] - 0.005f && v[2] >= v[1] - 0.005f;
					if (!noGain || !rising)
						++failures;
					NkPrintfOutput("[traceur] BANC four blanc a rebonds, %s : sphere seule %.4f ; creux a 8 / 24 / 64 "
								   "rebonds %.4f / %.4f / %.4f "
								   "(jamais plus de 1,01, jamais en baisse, plancher %.2f) %s\n",
								   k.name, (double)seule, (double)v[0], (double)v[1], (double)v[2], (double)k.minimum,
								   (noGain && rising) ? "VERT" : "ROUGE");
				}
				{
					NkScMateriau m;
					m.color[0] = m.color[1] = m.color[2] = 0.8f;
					m.rugosite = 1.f;
					const float32 seule = FurnaceCase(m, false, 24, mutation, 64);
					const bool ok = Abs(seule - 0.8f) < 0.032f;
					if (!ok)
						++failures;
					NkPrintfOutput("[traceur] BANC four blanc a rebonds, diffus d'albedo 0,8 : sphere seule %.4f "
								   "(attendu 0,8 a 4 %%) %s\n",
								   (double)seule, ok ? "VERT" : "ROUGE");
				}
				if (mutation)
					NkPrintfOutput("[traceur] BANC four blanc a rebonds : CONTRE-EPREUVE NK_FOUR_BLANC_MUTATION=1 "
								   "(Lambert sans 1/pi), %d echec(s) "
								   "%s\n",
								   (int)failures, failures > 0 ? "(le banc voit la faute)" : "(LE BANC NE VOIT RIEN)");
				return failures;
			}
		} // namespace

		int32 NkTcBanc() {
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
				red.classe = NK_MaterialClass_Wood;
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
