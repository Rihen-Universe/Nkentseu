/**
 * @file NkPathTracerInternal.h
 * @brief Traceur de chemins : types, calculs et déclarations que ses unités de compilation partagent.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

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

namespace nkentseu {
	namespace renderer {

		namespace pt_interne {
			constexpr float32 kPi = 3.14159265358979f; ///< Le nombre pi.

			/// @brief Vecteur à trois composantes du traceur.
			struct NkTracerV3 {
					float32 x, y, z; ///< Les trois composantes.
			};

			/// @brief Construit un vecteur.
			/// @param a Première composante.
			/// @param b Deuxième.
			/// @param c Troisième.
			/// @return Le vecteur.
			inline NkTracerV3 Mk(float32 a, float32 b, float32 c) {
				return NkTracerV3{a, b, c};
			}

			/// @brief Somme de deux vecteurs.
			/// @param a Premier.
			/// @param b Second.
			/// @return Le résultat.
			inline NkTracerV3 operator+(NkTracerV3 a, NkTracerV3 b) {
				return NkTracerV3{a.x + b.x, a.y + b.y, a.z + b.z};
			}

			/// @brief Différence de deux vecteurs.
			/// @param a Premier.
			/// @param b Second.
			/// @return Le résultat.
			inline NkTracerV3 operator-(NkTracerV3 a, NkTracerV3 b) {
				return NkTracerV3{a.x - b.x, a.y - b.y, a.z - b.z};
			}

			/// @brief Vecteur multiplié par un nombre.
			/// @param a Vecteur.
			/// @param s Facteur.
			/// @return Le résultat.
			inline NkTracerV3 operator*(NkTracerV3 a, float32 s) {
				return NkTracerV3{a.x * s, a.y * s, a.z * s};
			}

			/// @brief Produit composante par composante de deux vecteurs.
			/// @param a Premier.
			/// @param b Second.
			/// @return Le résultat.
			inline NkTracerV3 Mul(NkTracerV3 a, NkTracerV3 b) {
				return NkTracerV3{a.x * b.x, a.y * b.y, a.z * b.z};
			}

			/// @brief Produit scalaire.
			/// @param a Premier.
			/// @param b Second.
			/// @return Le produit.
			inline float32 Dot(NkTracerV3 a, NkTracerV3 b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			/// @brief Produit vectoriel.
			/// @param a Premier.
			/// @param b Second.
			/// @return Le produit.
			inline NkTracerV3 Cross(NkTracerV3 a, NkTracerV3 b) {
				return NkTracerV3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
			}

			/// @brief Racine carrée.
			/// @param x Nombre.
			/// @return La racine.
			inline float32 Root(float32 x) {
				return math::NkSqrt(x > 0.f ? x : 0.f);
			}

			/// @brief Vecteur unitaire.
			/// @param a Vecteur.
			/// @return Le vecteur normalisé.
			inline NkTracerV3 Norm(NkTracerV3 a) {
				const float32 l = Root(Dot(a, a));
				return l > 1e-20f ? a * (1.f / l) : NkTracerV3{0.f, 1.f, 0.f};
			}

			/// @brief Luminance d'une couleur.
			/// @param c Couleur.
			/// @return La luminance.
			inline float32 Luminance(NkTracerV3 c) {
				return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z;
			}

			/// @brief Le plus petit de deux nombres.
			/// @param a Premier.
			/// @param b Second.
			/// @return Le minimum.
			inline float32 Min(float32 a, float32 b) {
				return a < b ? a : b;
			}

			/// @brief Le plus grand de deux nombres.
			/// @param a Premier.
			/// @param b Second.
			/// @return Le maximum.
			inline float32 Max(float32 a, float32 b) {
				return a > b ? a : b;
			}

			/// @brief Valeur absolue.
			/// @param a Nombre.
			/// @return La valeur absolue.
			inline float32 Abs(float32 a) {
				return a < 0.f ? -a : a;
			}

			/// @brief Construit un repère autour d'une normale.
			/// @param n La normale.
			/// @param t Reçoit la tangente.
			/// @param b Reçoit la bitangente.
			inline void Base(NkTracerV3 n, NkTracerV3 &t, NkTracerV3 &b) {
				const NkTracerV3 a = Abs(n.y) < 0.9f ? NkTracerV3{0.f, 1.f, 0.f} : NkTracerV3{1.f, 0.f, 0.f};
				t = Norm(Cross(a, n));
				b = Cross(n, t);
			}

			/// @brief PCG32 (O'Neill 2014)
			struct NkRng {
					uint64 s; ///< État du générateur.

					/// @brief Tire le nombre entier suivant.
					/// @return Le tirage.
					uint32 Next() {
						const uint64 old = s;
						s = old * 6364136223846793005ULL + 1442695040888963407ULL;
						const uint32 x = (uint32)(((old >> 18u) ^ old) >> 27u);
						const uint32 r = (uint32)(old >> 59u);
						return (x >> r) | (x << ((0u - r) & 31u));
					}

					/// @brief Tire un nombre entre zéro et un.
					/// @return Le tirage.
					float32 F() {
						return (float32)(Next() >> 8) * (1.f / 16777216.f);
					}
			};

			/// @brief Brouille un entier pour semer le générateur.
			/// @param x La valeur.
			/// @return La valeur brouillée.
			inline uint64 Blend(uint64 x) {
				x ^= x >> 33;
				x *= 0xff51afd7ed558ccdULL;
				x ^= x >> 33;
				x *= 0xc4ceb9fe1a85ec53ULL;
				x ^= x >> 33;
				return x;
			}

			/// @brief Un triangle de la scène du traceur.
			struct NkTriangle {
					NkTracerV3 v0, e1, e2; ///< Premier sommet et les deux arêtes qui en partent.
					uint32 i0, i1, i2; ///< Indices des trois sommets.
					int32 mat; ///< Matière du triangle.
			};

			/// @brief Un nœud de l'arbre de boîtes.
			struct NkTracerNode {
					float32 mn[3], mx[3]; ///< Boîte englobante du nœud.
					int32 g;  ///< feuille : premier triangle ; sinon : enfant gauche (droit = g + 1)
					int32 nb; ///< > 0 : feuille
			};

			/// @brief Une carte de couleur en mémoire.
			struct NkTracerMap {
					int32 w = 0, h = 0; ///< Largeur et hauteur de la carte.
					NkVector<uint8> rgb; ///< Pixels en couleur.
					float32 moy[3] = {1.f, 1.f, 1.f}; ///< Couleur moyenne de la carte.
			};

			/// @brief (11/11/2026, nkcraft-arbres) UNE CARTE D'OBJET (NkScMateriau::carte) : RGBA, lue aux UV du
			///        maillage
			struct NkObjectMap {
					int32 w = 0, h = 0; ///< Largeur et hauteur de la carte.
					NkVector<uint8> rgba; ///< Pixels avec leur alpha.
					char path[600] = {0}; ///< la cle : le chemin (et, pour une photo, « couleur|orm »)
					/// @brief (13/11/2026) une PHOTO CC0 (NkMatieresPhoto) : l'alpha porte la RUGOSITE (orm.g de la
					///        carte
					/// cuite), pas un masque -- la matiere a photo n'a pas de seuil d'alpha
					bool rugA = false;
					/// @brief (13/11) metres par repetition (NkScMateriau::scaleMap) : les UV divisees ; 0 : telles
					///        quelles
					float32 scale = 0.f;
			};

			constexpr int32 kGrK = 16; ///< (04/12/2026) lampes par case de la grille des lampes

			/// @brief La scène préparée : triangles, arbre, cartes et lampes.
			struct NkTracerScene {
					bool isReady = false; ///< Vrai quand la scène est préparée.
					NkScArchviz s; ///< La scène d'architecture d'origine.
					NkVector<NkTriangle> tris; ///< Les triangles.
					NkVector<NkTracerNode> nodes; ///< Les nœuds de l'arbre de boîtes.
					NkVector<uint32> order; ///< Ordre des triangles dans l'arbre.
					NkTracerMap maps[NK_MaterialClass_Count]; ///< Les cartes, une par classe de matière.
					NkVector<NkObjectMap> cobj; ///< (11/11) les cartes d'objet chargees
					NkVector<int32> mapOf;	  ///< (11/11) par matiere : sa carte d'objet dans `cobj`, -1 aucune
					NkVector<int32> normalOf; ///< (13/11) par matiere : sa carte NORMALE (photo) dans `cobj`, -1 aucune
					float32 lin[256]; ///< Table de conversion vers le linéaire.
					NkVector<float32> cdfSources; ///< Probabilités cumulées des lampes.
					float32 totalPower = 0.f; ///< Puissance totale des lampes.
					// (04/12/2026) LA GRILLE DES LAMPES (NK_TRACEUR_GRILLE_LAMPES=<cote d'une case, m>, opt-in ;
					// voir LightGrid) : par case, les kGrK lampes qui eclairent VRAIMENT la case (puissance / d2
					// x visibilite mesuree), cumul normalise ; une candidate RIS sur grAlpha y est tiree, les autres
					// selon la puissance (le melange garde l'estimateur sans biais). Sans la variable : grille = false,
					// rien ne change.
					bool grid = false; ///< Vrai si la grille des lampes est construite.
					bool gridMutation = false; ///< contre-epreuve : le poids ignore le melange (biais attendu)
					float32 grMin[3] = {0.f, 0.f, 0.f}; ///< Coin minimal de la grille.
					float32 grCase = 1.f; ///< Côté d'une case.
					int32 grN[3] = {0, 0, 0}; ///< Nombre de cases par axe.
					float32 grAlpha = 0.75f; ///< Part des tirages qui viennent de la grille.
					NkVector<int32> grIdx;		 ///< ncases x kGrK, -1 : vide
					NkVector<float32> grCdf;	 ///< ncases x kGrK, cumul normalise (le dernier rempli vaut 1)
					bool benchMutation = false;	 ///< contre-epreuve du banc : Lambert sans 1/pi
					bool mutationVernis = false; ///< (10/11) contre-epreuve : la base n'est plus attenuee par le vernis
			};

			/// @brief La scène courante du traceur.
			/// @return La scène.
			NkTracerScene &G();

			extern uint64 gNonFinis;
			// compteurs de traversee (par fil) : noeuds visites, triangles testes
			extern thread_local uint64 tNodes, tTris;
			extern uint64 gNodes, gTriangles;

			// ── BVH (SAH a casiers) ─────────────────────────────────────────────
			/// @brief Une boîte englobante, vide par défaut.
			struct NkTracerBox {
					/// @brief Coins minimal et maximal.
					float32 mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f};

					/// @brief Agrandit la boîte pour contenir un point.
					/// @param p Le point.
					void Added(const float32 *p) {
						for (int32 a = 0; a < 3; ++a) {
							mn[a] = Min(mn[a], p[a]);
							mx[a] = Max(mx[a], p[a]);
						}
					}

					/// @brief Agrandit la boîte pour contenir une autre.
					/// @param b La boîte.
					void Added(const NkTracerBox &b) {
						for (int32 a = 0; a < 3; ++a) {
							mn[a] = Min(mn[a], b.mn[a]);
							mx[a] = Max(mx[a], b.mx[a]);
						}
					}

					/// @brief La surface de la boîte.
					/// @return L'aire.
					float32 Area() const {
						const float32 d0 = mx[0] - mn[0], d1 = mx[1] - mn[1], d2 = mx[2] - mn[2];
						if (d0 < 0.f)
							return 0.f;
						return 2.f * (d0 * d1 + d1 * d2 + d2 * d0);
					}
			};

			/// @brief La boîte d'un triangle.
			/// @param t Le triangle.
			/// @param b Reçoit la boîte.
			void TriangleBox(const NkTriangle &t, NkTracerBox &b);

			/// @brief Le centre d'un triangle sur un axe.
			/// @param t Le triangle.
			/// @param a L'axe.
			/// @return La coordonnée.
			float32 Center(const NkTriangle &t, int32 a);

			/// @brief remplit le noeud `ni` (deja alloue) ; les deux enfants sont alloues COTE A COTE
			/// avant de descendre (la traversee lit le droit en g + 1)
			void Build(NkTracerScene &g, int32 ni, int32 begin, int32 end, int32 prof);

			/// @brief Le point touché par un rayon.
			struct NkImpact {
					/// @brief Distance du point touché et ses coordonnées barycentriques.
					float32 t = 1e30f, b1 = 0.f, b2 = 0.f;
					int32 sorting = -1; ///< Indice du triangle touché, -1 sans impact.
			};

			/// @brief Teste un rayon contre la boîte d'un nœud.
			/// @param n Le nœud.
			/// @param o Origine.
			/// @param inv Inverse de la direction.
			/// @param tmax Distance maximale.
			/// @param tEntry Reçoit la distance d'entrée.
			/// @return Vrai si le rayon touche la boîte.
			inline bool RayBox(const NkTracerNode &n, NkTracerV3 o, NkTracerV3 inv, float32 tmax, float32 &tEntry) {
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

			/// @brief (13/11/2026) LE MILIEU PARTICIPANT (la lumiere volumetrique : brouillard, rayons de soleil,
			///        poussiere) --
			/// un milieu HOMOGENE dans une boite : coefficient d'extinction `sigma` (par metre), albedo de diffusion,
			/// phase de Henyey-Greenstein `g`. Pose pour un rendu (NkTcSettings.volDensity > 0), lu par Chemin et
			/// Transmission.
			struct NkMiddle {
					bool active = false; ///< Vrai si le milieu est actif.
					float32 sigma = 0.f, albedo = 0.9f, g = 0.3f; ///< Densité, albédo et anisotropie du milieu.
					NkTracerV3 mn{0.f, 0.f, 0.f}, mx{0.f, 0.f, 0.f}; ///< Boîte qui borne le milieu.
			};

			extern NkMiddle gMiddle;

			/// @brief l'intervalle [t0, t1] du rayon dans la boite du milieu, borne a [0, tmax] ; faux s'il est vide
			inline bool MiddleInterval(NkTracerV3 o, NkTracerV3 d, float32 tmax, float32 &t0, float32 &t1) {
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

			/// @brief la transmittance du milieu le long d'un segment [0, tmax] (l'ombre a travers le brouillard)
			inline float32 TrMedium(NkTracerV3 o, NkTracerV3 d, float32 tmax) {
				float32 t0, t1;
				if (!gMiddle.active || !MiddleInterval(o, d, tmax, t0, t1))
					return 1.f;
				return math::NkExp(-gMiddle.sigma * (t1 - t0));
			}

			/// @brief la phase de Henyey-Greenstein (par steradian) ; `c` : cosinus entre la propagation entrante et
			///        sortante
			inline float32 PhaseHG(float32 c, float32 gg) {
				const float32 den = 1.f + gg * gg - 2.f * gg * c;
				return (1.f - gg * gg) / (4.f * kPi * den * Root(Max(den, 1e-6f)));
			}

			/// @brief Teste un rayon contre un triangle.
			/// @param t Le triangle.
			/// @param o Origine.
			/// @param d Direction.
			/// @param tmin Distance minimale.
			/// @param tmax Distance maximale.
			/// @param tt Reçoit la distance du point touché.
			/// @param u Reçoit la première coordonnée barycentrique.
			/// @param v Reçoit la seconde.
			/// @return Vrai si le triangle est touché.
			inline bool MT(const NkTriangle &t, NkTracerV3 o, NkTracerV3 d, float32 tmin, float32 tmax, float32 &tt, float32 &u,
						   float32 &v) {
				const NkTracerV3 p = Cross(d, t.e2);
				const float32 det = Dot(t.e1, p);
				if (Abs(det) < 1e-14f)
					return false;
				const float32 inv = 1.f / det;
				const NkTracerV3 s = o - t.v0;
				u = Dot(s, p) * inv;
				if (u < 0.f || u > 1.f)
					return false;
				const NkTracerV3 q = Cross(s, t.e1);
				v = Dot(d, q) * inv;
				if (v < 0.f || u + v > 1.f)
					return false;
				tt = Dot(t.e2, q) * inv;
				return tt > tmin && tt < tmax;
			}

			/// @brief Inverse composante par composante d'une direction.
			/// @param d La direction.
			/// @return L'inverse.
			NkTracerV3 Inv(NkTracerV3 d);

			/// @brief (11/11/2026, nkcraft-arbres) LE TEXEL DE LA CARTE D'OBJET de la matiere du triangle `t` aux
			/// barycentriques (b1, b2) : UV du maillage, repetees, v = 0 en HAUT de l'image (convention des
			/// primitives et de l'atelier ; les cartes procedurales, elles, se lisent v = 0 en bas). nullptr sans
			/// carte.
			/// Le meme calcul que ObjectTexel de traceur_chemins.comp.nksl.
			inline const uint8 *MapTexel(const NkTracerScene &g, int32 ic, const NkTriangle &t, float32 b1, float32 b2);

			/// @brief Le texel de la carte d'objet au point touché.
			/// @param g La scène.
			/// @param t Le triangle.
			/// @param b1 Première coordonnée barycentrique.
			/// @param b2 Seconde.
			/// @return L'adresse du texel, ou nul.
			inline const uint8 *ObjectTexel(const NkTracerScene &g, const NkTriangle &t, float32 b1, float32 b2) {
				const int32 ic = (t.mat >= 0 && (usize)t.mat < g.mapOf.Size()) ? g.mapOf.Data()[t.mat] : -1;
				return MapTexel(g, ic, t, b1, b2);
			}

			/// @brief (13/11) la meme lecture pour toute carte de `cobj` (la normale d'une photo : g.normalOf)
			inline const uint8 *MapTexel(const NkTracerScene &g, int32 ic, const NkTriangle &t, float32 b1, float32 b2) {
				if (ic < 0 || (usize)ic >= g.cobj.Size())
					return nullptr;
				const NkObjectMap &c = g.cobj.Data()[ic];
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

			/// @brief LE MASQUE : faux si l'impact tombe sur un texel plus transparent que le seuil de la matiere
			/// (une feuille detouree : le rayon passe a cote de la feuille, dans la carte).
			inline bool AlphaPasse(const NkTracerScene &g, const NkTriangle &t, float32 b1, float32 b2) {
				const float32 threshold = g.s.mats.Data()[t.mat].mask;
				if (threshold <= 0.f)
					return true;
				const uint8 *px = ObjectTexel(g, t, b1, b2);
				return px == nullptr || (float32)px[3] >= threshold * 255.f;
			}

			/// @brief Lance un rayon dans la scène.
			/// @param g La scène.
			/// @param o Origine.
			/// @param d Direction.
			/// @param tmax Distance maximale.
			/// @param h Reçoit l'impact.
			/// @return Vrai si quelque chose est touché.
			bool Tracer(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 d, float32 tmax, NkImpact &h);

			/// @brief (03/12/2026) LA LOI DE BEER-LAMBERT : la transmittance de `l` metres d'un milieu d'absorption
			/// `s` (1/m, par canal) ; le meme calcul que Absorbee du nuanceur
			inline NkTracerV3 Absorbee(NkTracerV3 s, float32 l) {
				return Mk(math::NkExp(-s.x * l), math::NkExp(-s.y * l), math::NkExp(-s.z * l));
			}

			/// @brief (03/12/2026) LA CONTRE-EPREUVE du banc de l'absorption, lue une fois : NK_ABSORPTION_MUTATION=1
			/// retourne l'entree et la sortie (le milieu pose du MAUVAIS cote de la surface, au chemin et aux rayons
			/// d'ombre) ; sans la variable : faux. Le nuanceur fait de meme (NK_ABSORPTION_MUTATION defini par
			/// NkTracerGPU.cpp).
			bool MutationAbsorption();

			// (05/12/2026) LE BANC DE LA VITRE SEUL (NkTcGlassBench) : vrai, le soleil n'est plus tire par la
			// lumiere directe et le chemin le compte quand un rebond tombe dans son disque, apres tout rebond
			// (l'estimateur du seul rebond, sans rayon d'ombre : la reference de la regle du compte). Faux hors du banc
			// : rien ne change.
			extern bool gBenchDiskOnly;
			/// @brief Transmission le long d'un segment : 0 si un opaque le coupe ; le verre (mince)
			/// laisse passer (1 - F normal) x teinte.
			/// (03/12/2026) `sig0` : l'absorption du milieu ou part le rayon (Ctx::absPath) ; non nul, les
			/// dielectriques absorbants traverses comptent aussi leur volume (Beer-Lambert, l'entree et la sortie lues
			/// sur la normale) ; nul (le defaut : sondes, temps reel, portails) : le calcul d'avant, au bit pres.
			NkTracerV3 TransmissionSurfaces(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 d, float32 tmax, const NkTracerV3 *sig0 = nullptr);
			/// @brief La case de la grille des lampes qui contient un point.
			/// @param g La scène.
			/// @param p Le point.
			/// @return L'indice de la case.
			int32 GridCell(const NkTracerScene &g, NkTracerV3 p);			 // (04/12/2026) la grille des lampes
			/// @brief La probabilité d'une lampe dans une case.
			/// @param g La scène.
			/// @param c La case.
			/// @param i La lampe.
			/// @return La probabilité.
			float32 QCase(const NkTracerScene &g, int32 c, int32 i); // (04/12/2026)

			// (13/11) LES CONTRE-EPREUVES des bancs du milieu (processeur), lues une fois : NK_MILIEU_MUTATION=1 -> 1,
			// les rayons d'ombre ignorent le milieu ; =phase -> 2, la phase est retournee (evaluee et tiree avec -g) ;
			// =suite -> 3, le chemin s'arrete a la premiere diffusion (diffusion simple seulement). Sans la variable :
			// 0.
			/// @brief La contre-épreuve du milieu demandée par l'environnement, lue une fois.
			/// @return Le numéro, zéro sans elle.
			int32 MiddleMutation();

			/// @brief le parametre g de la phase, tel que le chemin l'emploie (retourne par la contre-epreuve « phase
			///        »)
			float32 GMiddle();

			/// @brief (13/11) la transmission d'un rayon d'ombre : les surfaces (vitres, feuilles) x le milieu
			///        participant
			/// (03/12/2026) `sig0` : voir TransmissionSurfaces (nul : le calcul d'avant)
			NkTracerV3 Transmission(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 d, float32 tmax, const NkTracerV3 *sig0 = nullptr);

			/// @brief La part de lumière qui traverse les surfaces le long d'un rayon.
			/// @param g La scène.
			/// @param o Origine.
			/// @param d Direction.
			/// @param tmax Distance maximale.
			/// @param sig0 Tolérance de luminance.
			/// @return La transmission par couleur.
			NkTracerV3 TransmissionSurfaces(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 d, float32 tmax, const NkTracerV3 *sig0);

			// ── matieres ──────────────────────────────────────────────────────────
			/// @brief Une surface au point touché, matière résolue.
			struct NkTracerSurface {
					/// @brief Point, normale géométrique, normale d'ombrage, couleur et émission.
					NkTracerV3 p, ng, ns, albedo, emis;
					float32 rug, metal; ///< Rugosité et métallicité.
					float32 lustre = 0.f, lustreRug = 0.4f; ///< (10/11) le lustre des fibres (tissu, velours)
					/// @brief (10/11) le vernis (clearcoat, normale lisse ns) et la normale de la BASE `nb`
					/// (inclinee par les paillettes ; = ns sans paillettes)
					float32 vernis = 0.f, vernisRug = 0.03f;
					NkTracerV3 nb; ///< Normale secondaire.
					bool verre; ///< Vrai si la surface est du verre.
					int32 mat; ///< Matière de la surface.
					/// @brief (11/11) la feuille mince : la part transmise en diffus par l'autre face (0 : opaque)
					float32 trans = 0.f;
					/// @brief (02/12/2026) l'indice du dielectrique (NkScMateriau::indice) ; 0 : le verre, 1,5
					float32 index = 0.f;
					/// @brief (03/12/2026) l'absorption en volume du dielectrique (NkScMateriau::absorption, 1/m) et
					/// son drapeau (une composante > 0) ; faux : la traversee ne change pas le milieu du chemin, comme
					/// avant
					NkTracerV3 absorption{0.f, 0.f, 0.f};
					bool absorbe = false; ///< Vrai si la surface absorbe le chemin.
			};

			// (10/11/2026) LES PAILLETTES : une cellule cubique de cote `taille` (monde) = une paillette, de
			// normale tiree au hasard autour de n (amplitude 0,6 x quantite par axe, cube [-1, 1]^3). Le
			// meme hachage que traceur_chemins.comp.nksl (entiers 32 bits) : memes paillettes des deux cotes.
			constexpr float32 kPaillettesIncl = kNkCpTilt; ///< NkCarPaint.h

			/// @brief Tire un entier pour les paillettes.
			/// @param e État du tirage.
			/// @return Le tirage.
			inline uint32 PcgPaillette(uint32 &e) {
				e = e * 747796405u + 2891336453u;
				const uint32 w = ((e >> ((e >> 28u) + 4u)) ^ e) * 277803737u;
				return (w >> 22u) ^ w;
			}

			/// @brief La normale d'une paillette au point.
			/// @param p Point.
			/// @param n Normale de la surface.
			/// @param amount Force des paillettes.
			/// @param size Taille des paillettes.
			/// @return La normale de la paillette.
			NkTracerV3 FlakeNormal(NkTracerV3 p, NkTracerV3 n, float32 amount, float32 size);

			/// @brief (10/11) l'argile : albedo et rugosite de la maquette blanche (le meme chiffre que le nuanceur GPU
			///        et le
			/// temps reel)
			constexpr float32 kArgileAlbedo = 0.8f;
			constexpr float32 kArgileRug = 0.6f; ///< Rugosité de l'argile du mode argile.

			/// @brief Résout la surface au point touché.
			/// @param g La scène.
			/// @param h L'impact.
			/// @param o Origine du rayon.
			/// @param d Direction du rayon.
			/// @param withoutMaps Vrai pour ignorer les cartes.
			/// @param withoutClearcoat Vrai pour ignorer le vernis.
			/// @param argile Vrai pour le mode argile.
			/// @param S Reçoit la surface.
			void Surf(const NkTracerScene &g, const NkImpact &h, NkTracerV3 o, NkTracerV3 d, bool withoutMaps, bool withoutClearcoat, bool argile,
					  NkTracerSurface &S);

			/// @brief Dit si la loi d'énergie d'avant est demandée.
			/// @return Vrai si elle l'est.
			inline bool EnergyBefore(); // (28/12/2026) NK_ENERGIE_AVANT=1 : la loi d'avant, definie plus bas

			/// @brief GGX (Trowbridge-Reitz), Smith separable, Schlick
			inline float32 DGgx(float32 nh, float32 a2) {
				const float32 d = nh * nh * (a2 - 1.f) + 1.f;
				// (28/12/2026) ESSAYE ET RETIRE : le garde-fou 1e-12 remplace par 1e-18 (hypothese : il fausse
				// D pour un vernis de rugosite 0,03). Le four blanc du vernis n'a pas bouge d'un chiffre (1,0377) :
				// refute.
				return a2 / (kPi * d * d + 1e-12f);
			}

			/// @brief Terme de masquage de Smith pour un côté.
			/// @param nx Cosinus avec la normale.
			/// @param a2 Carré de la rugosité.
			/// @return Le terme.
			inline float32 G1(float32 nx, float32 a2) {
				return 2.f * nx / (nx + Root(a2 + (1.f - a2) * nx * nx) + 1e-12f);
			}

			/// @brief Fresnel de Schlick.
			/// @param f0 Réflectance à incidence normale.
			/// @param c Cosinus.
			/// @return La réflectance.
			inline NkTracerV3 Schlick(NkTracerV3 f0, float32 c) {
				const float32 k = (1.f - c);
				const float32 k5 = k * k * k * k * k;
				return f0 + (NkTracerV3{1.f, 1.f, 1.f} - f0) * k5;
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
			/// @brief Dit si la loi d'énergie d'avant est demandée, pour le banc.
			/// @return Vrai si elle l'est.
			inline bool EnergyBefore() {
				static const bool sBefore = [] {
					const char *v = env::GetEnvVar("NK_ENERGIE_AVANT");
					return v != nullptr && v[0] == '1';
				}();
				return sBefore;
			}

			/// @brief lecture bilineaire d'une table de `rows` rangees de 16 valeurs : x de 0 a 1 sur les 16 noeuds, y
			///        sur les
			/// rangees
			inline float32 EnergyRead(const float32 *t, int32 rows, float32 x, float32 y) {
				const float32 fx = Min(Max(x, 0.f), 1.f) * 15.f, fy = Min(Max(y, 0.f), 1.f) * (float32)(rows - 1);
				const int32 x0 = (int32)fx < 14 ? (int32)fx : 14, y0 = (int32)fy < rows - 2 ? (int32)fy : rows - 2;
				const float32 tx = fx - (float32)x0, ty = fy - (float32)y0;
				const float32 *a = t + y0 * 16 + x0, *b = a + 16;
				return (a[0] * (1.f - tx) + a[1] * tx) * (1.f - ty) + (b[0] * (1.f - tx) + b[1] * tx) * ty;
			}

			/// @brief Ramène un cosinus sur l'axe de la table d'énergie.
			/// @param mu Cosinus.
			/// @return La coordonnée dans la table.
			inline float32 EnergyMu(float32 mu) {
				return (mu - 0.02f) / 0.98f;
			}

			/// @brief Ramène une rugosité sur l'axe de la table d'énergie.
			/// @param rug Rugosité.
			/// @return La coordonnée dans la table.
			inline float32 EnergyRug(float32 rug) {
				return (rug - 0.05f) / 0.95f;
			}

			/// @brief Lit la table d'énergie réfléchie E.
			/// @param mu Cosinus.
			/// @param rug Rugosité.
			/// @return La valeur interpolée.
			inline float32 EnergyE(float32 mu, float32 rug) {
				return EnergyRead(kNkEnergyE, 16, EnergyMu(mu), EnergyRug(rug));
			}

			/// @brief Lit la table d'énergie B.
			/// @param mu Cosinus.
			/// @param rug Rugosité.
			/// @return La valeur interpolée.
			inline float32 EnergyB(float32 mu, float32 rug) {
				return EnergyRead(kNkEnergyB, 16, EnergyMu(mu), EnergyRug(rug));
			}

			/// @brief Lit une table moyenne selon la rugosité.
			/// @param t La table.
			/// @param rug Rugosité.
			/// @return La valeur interpolée.
			inline float32 EnergyAvg(const float32 *t, float32 rug) {
				const float32 f = Min(Max(EnergyRug(rug), 0.f), 1.f) * 15.f;
				const int32 i = (int32)f < 14 ? (int32)f : 14;
				return t[i] * (1.f - (f - (float32)i)) + t[i + 1] * (f - (float32)i);
			}

			/// @brief Lit la table du lustre.
			/// @param mu Cosinus.
			/// @param al Rugosité du lustre.
			/// @return La valeur interpolée.
			inline float32 EnergyL(float32 mu, float32 al) {
				return EnergyRead(kNkEnergyL, 8, EnergyMu(mu), (al - 0.07f) / 0.93f);
			}

			/// @brief le facteur de la diffusion multiple pour une reflectance moyenne Favg
			inline float32 EnergyFms(float32 favg, float32 eavg) {
				return favg * favg * eavg / Max(1e-4f, 1.f - favg * (1.f - eavg));
			}

			/// @brief l'albedo du reflet dielectrique (F0 = 0,04), diffusion multiple comprise, vu sous mu
			inline float32 EnergyDielectric(float32 mu, float32 rug) {
				const float32 e = EnergyE(mu, rug), b = EnergyB(mu, rug);
				const float32 fms = EnergyFms(0.04f + 0.96f / 21.f, EnergyAvg(kNkEnergyEavg, rug));
				return 0.04f * (e - b) + b + fms * (1.f - e);
			}

			/// @brief L'énergie moyenne réfléchie par un isolant.
			/// @param rug Rugosité.
			/// @return La part moyenne.
			inline float32 EnergyDielectricAvg(float32 rug) {
				const float32 e = EnergyAvg(kNkEnergyEavg, rug), b = EnergyAvg(kNkEnergyBavg, rug);
				return 0.04f * (e - b) + b + EnergyFms(0.04f + 0.96f / 21.f, e) * (1.f - e);
			}

			/// @brief BSDF opaque de la BASE : valeur f x cos(wi), autour de la normale `n` (S.ns, ou la normale
			/// de la paillette S.nb). Avec n = S.ns : le calcul d'avant, au bit pres.
			NkTracerV3 EvalBase(const NkTracerScene &g, const NkTracerSurface &S, NkTracerV3 n, NkTracerV3 wo, NkTracerV3 wi);

			/// @brief (10/11/2026) l'albedo directionnel du vernis (dielectrique n = 1,5, F0 = 0,04), vu sous nv : ce
			/// que la couche renvoie, et donc ce qu'elle retire a la base (Cycles : la base x (1 - albedo du
			/// vernis vu), mesure le 10/11 : le reflet large d'une base noire sous un vernis garde 94 %)
			inline float32 AlbedoVernis(float32 nv) {
				const float32 k = 1.f - (nv < 0.f ? 0.f : (nv > 1.f ? 1.f : nv));
				return 0.04f + 0.96f * k * k * k * k * k;
			}

			/// @brief BSDF opaque : valeur f x cos(wi) -- la base (normale de paillette), puis le vernis (normale
			///        lisse)
			NkTracerV3 EvalBsdf(const NkTracerScene &g, const NkTracerSurface &S, NkTracerV3 wo, NkTracerV3 wi);

			/// @brief La probabilité de tirer le lobe spéculaire.
			/// @param S La surface.
			/// @return La probabilité.
			float32 ProbaSpec(const NkTracerSurface &S);

			/// @brief la part des tirages donnee au lobe du vernis (net : il porte le reflet du ciel)
			inline float32 ProbaVernis(const NkTracerSurface &S) {
				return S.vernis > 0.f ? Min(0.5f, 0.2f + 0.3f * S.vernis) : 0.f;
			}

			/// @brief La densité de tirage des lobes de base.
			/// @param S La surface.
			/// @param n Normale.
			/// @param wo Direction sortante.
			/// @param wi Direction entrante.
			/// @return La densité.
			float32 PdfBase(const NkTracerSurface &S, NkTracerV3 n, NkTracerV3 wo, NkTracerV3 wi);

			/// @brief La densité de tirage du reflet.
			/// @param S La surface.
			/// @param wo Direction sortante.
			/// @param wi Direction entrante.
			/// @return La densité.
			float32 ReflectionPdf(const NkTracerSurface &S, NkTracerV3 wo, NkTracerV3 wi);

			/// @brief (11/11/2026) la feuille mince : une part pT = t / (1 + t) des tirages va au lobe transmis
			inline float32 ProbaTransmis(const NkTracerSurface &S) {
				return S.trans > 0.f ? S.trans / (1.f + S.trans) : 0.f;
			}

			/// @brief La densité de tirage de la réflectance complète.
			/// @param S La surface.
			/// @param wo Direction sortante.
			/// @param wi Direction entrante.
			/// @return La densité.
			float32 PdfBsdf(const NkTracerSurface &S, NkTracerV3 wo, NkTracerV3 wi);

			/// @brief La densité de tirage du reflet, seconde déclaration.
			/// @param S La surface.
			/// @param wo Direction sortante.
			/// @param wi Direction entrante.
			/// @return La densité.
			float32 ReflectionPdf(const NkTracerSurface &S, NkTracerV3 wo, NkTracerV3 wi);

			/// @brief un tirage GGX autour de n, de rugosite rug (u1, u2 donnes)
			NkTracerV3 SampleGgx(NkTracerV3 n, float32 rug, NkTracerV3 wo, float32 u1, float32 u2);

			/// @brief Tire une direction selon les lobes de base.
			/// @param S La surface.
			/// @param n Normale.
			/// @param wo Direction sortante.
			/// @param r Générateur.
			/// @return La direction tirée.
			NkTracerV3 SampleBase(const NkTracerSurface &S, NkTracerV3 n, NkTracerV3 wo, NkRng &r);

			/// @brief Tire une direction selon la réflectance complète.
			/// @param S La surface.
			/// @param wo Direction sortante.
			/// @param r Générateur.
			/// @return La direction tirée.
			NkTracerV3 SampleBsdf(const NkTracerSurface &S, NkTracerV3 wo, NkRng &r);

			/// @brief La lumière du ciel dans une direction.
			/// @param g La scène.
			/// @param d Direction.
			/// @return La couleur.
			NkTracerV3 Ciel(const NkTracerScene &g, NkTracerV3 d);

			/// @brief Ce qu'un fil de rendu connaît et compte.
			struct NkCtx {
					const NkTcSettings *r; ///< Les réglages du rendu.
					NkTracerV3 soleil, soleilE; ///< Direction et lumière du soleil.
					float32 cosSoleil; ///< Cosinus du demi-angle du soleil.
					uint64 rays; ///< Nombre de rayons lancés.
					uint64 nonFinis; ///< Nombre de valeurs non finies rejetées.
					/// @brief (10/11) rayon de SONDE : un rayon « secondaire » des le depart -- ni emission vue ni
					/// disque solaire (le temps reel les ajoute lui-meme), la lumiere aux impacts comprise
					bool probe = false;
					/// @brief (03/12/2026) l'absorption du milieu ou se trouve le chemin (1/m ; 0 : l'air) : Chemin
					/// l'ecrit a chaque traversee d'un dielectrique absorbant, les rayons d'ombre de Directe la lisent
					NkTracerV3 absPath{0.f, 0.f, 0.f};
			};

			/// @brief NEE : soleil + une source (RIS) ; renvoie la contribution (sans le debit)
			NkTracerV3 Directe(const NkTracerScene &g, NkCtx &c, const NkTracerSurface &S, NkTracerV3 wo, NkRng &r);

			/// @brief UN chemin ; aov : albedo et normale du premier impact diffus, profondeur
			/// (13/11) la LUMIERE DIRECTE en un point du milieu : le soleil (phase x eclairement x transmission, la
			/// boite comprise) et une source tiree selon la puissance (intensite / d^2 x phase x transmission /
			/// probabilite)
			NkTracerV3 MiddleDirect(const NkTracerScene &g, NkCtx &c, NkTracerV3 p, NkTracerV3 d, NkRng &r);

			/// @brief une direction tiree selon la phase de Henyey-Greenstein autour de la propagation `d`
			NkTracerV3 SampleHG(NkTracerV3 d, float32 gg, NkRng &r);

			/// @brief (13/11) `aDir` : la part DIRECTE du chemin (tout ce qui est compte jusqu'a la lumiere directe du
			///        premier
			/// impact non speculaire compris : emission vue, ciel vu par une vitre, soleil et sources sur ce point) ;
			/// le
			/// reste est l'INDIRECT -- le debruiteur les filtre a part (Debruiter2). Le meme partage que le nuanceur.
			NkTracerV3 Path(const NkTracerScene &g, NkCtx &c, NkTracerV3 o, NkTracerV3 d, NkRng &r, NkTracerV3 &aAlb, NkTracerV3 &aNrm, float32 &aZ, NkTracerV3 *aDir = nullptr);

			/// @brief Courbe filmique de réduction des hautes lumières.
			/// @param x Valeur linéaire.
			/// @return La valeur réduite.
			float32 Aces(float32 x);

			/// @brief Convertit une valeur linéaire en octet à l'écran.
			/// @param c Valeur.
			/// @return L'octet.
			uint8 Srgb8(float32 c);

			// (17/11/2026) LA SORTIE EN MEMOIRE (NkTcFinaliserSommesRGBA) : un chemin nul ecrit ici (L x H x 4, haut en
			// bas)
			extern uint8 *gRgbaOutput;

			/// @brief (24/11/2026, film-final-maison) LA TABLE DU sRGB : Srgb8 cherche une puissance (NkPow, en double)
			///        par
			/// canal, 6,2 millions par image 1920x1080 ; Aces rend [0, 1] : une table de 65 536 pas (le pas 1/65535
			/// deplace le code de 0,05 au plus : un code sur 255 au plus, aux frontieres d'arrondi). EN OPTION
			/// (NK_TRACEUR_SRGB_TABLE=1, le film) : sans elle, le calcul d'avant, au code pres, pour tous les autres
			/// bancs.
			struct NkTableSrgb {
					uint8 v[65536]; ///< La table des valeurs converties.

					/// @brief Remplit la table de conversion.
					NkTableSrgb() {
						for (int32 i = 0; i < 65536; ++i)
							v[i] = Srgb8((float32)i / 65535.f);
					}
			};

			/// @brief Convertit par la table.
			/// @param c Valeur linéaire.
			/// @return L'octet.
			inline uint8 Srgb8Table(float32 c) {
				static const NkTableSrgb t; // (initialisation garantie une fois, meme a plusieurs fils)
				if (!(c >= 0.f))		  // (NaN compris)
					c = 0.f;
				if (c > 1.f)
					c = 1.f;
				return t.v[(int32)(c * 65535.f + 0.5f)];
			}

			/// @brief Convertit la valeur écrite dans le fichier.
			/// @param c Valeur linéaire.
			/// @return L'octet.
			inline uint8 Srgb8Written(float32 c) {
				static const char *sTable = env::GetEnvVar("NK_TRACEUR_SRGB_TABLE");
				static const bool table = sTable && sTable[0] == '1';
				return table ? Srgb8Table(c) : Srgb8(c);
			}

			/// @brief (02/12/2026) `etalonner` : L'ETALONNAGE DES COULEURS du traceur final (NkColorGrading.h,
			/// NkTracerGradingSet) : la table posee par l'application, lue apres l'ACES, avant l'encodage sRGB, sur
			/// l'image finale seulement (jamais l'image brute). Aucune table posee (le defaut) : les memes calculs, au
			/// bit.
			bool WritePng(const char *path, const NkVector<float32> &rgb, int32 L, int32 H, float32 expo,
						  bool etalonner = false);

			/// @brief (24/11/2026, film-final-maison) LA FIN D'IMAGE EN TACHE DE FOND (NK_TRACEUR_ECRITURE_FOND=1, le
			///        film
			/// trace) : la finition (bloom, vignette, etalonnage), la conversion sRGB et le PNG de l'image se font sur
			/// UN fil a part pendant que la carte calcule l'image suivante ; une seule fin en cours (la suivante attend
			/// la precedente) ; NkTcWaitWrites() a la fin de la liste (NkRenduRealiste) et a chaque oubli d'historique.
			/// Sans la variable : le chemin d'avant, dans le fil du rendu.
			struct NkBackgroundEnd {
					threading::NkThread thread; ///< Le fil qui termine l'image.
					bool active = false; ///< Vrai tant qu'il travaille.
					bool ok = true; ///< Faux si l'écriture a échoué.
					char path[600] = {0}; ///< Chemin du fichier à écrire.
					NkVector<float32> rgb; ///< Les couleurs à finir.
					int32 L = 0, H = 0; ///< Largeur et hauteur.
					float32 expo = 1.f, tanHalfV = 1.f; ///< Exposition et demi-champ vertical.
					bool finition = false; ///< Vrai pour appliquer la finition.
					NkFinish end; ///< Les réglages de la finition.
			};

			/// @brief La finition en arrière-plan.
			/// @return Son état.
			NkBackgroundEnd &FF();

			/// @brief Dit si la finition en arrière-plan est demandée.
			/// @return Vrai si oui.
			bool BackgroundEndRequested();

			/// @brief Attend la fin de la finition en arrière-plan.
			void FinishBackgroundEnd();

			/// @brief rgb : l'image debruitee, AVANT l'exposition ; la tache l'expose, la finit et l'ecrit
			bool LaunchBackgroundEnd(const char *png, const NkVector<float32> &rgb, int32 L, int32 H, float32 expo,
									 const NkFinish &end, float32 tanHalfV);

			/// @brief LE DEBRUITEUR : ondelette a trous a arretes preservees (Dammertz et al. 2010), sur
			/// l'eclairement demodule, guide par normale, profondeur et variance de luminance.
			void Debruiter(NkVector<float32> &rgb, const NkVector<float32> &alb, const NkVector<float32> &nrm,
						   const NkVector<float32> &z, const NkVector<float32> &var, int32 L, int32 H,
						   bool rejeter = false);

			/// @brief (13/11/2026) UNE PASSE A-TROUS GUIDEE PAR LA VARIANCE (SVGF, Schied et al. 2017), en image fixe :
			///        `c` (n
			/// x 3, eclairement demodule) et `v` (n, variance de la moyenne de sa luminance) filtres ensemble sur
			/// `iter`
			/// iterations (pas 1, 2, 4...). La variance est PREFILTREE (gaussienne 3 x 3) a chaque iteration : l'arret
			/// sur la luminance suivait sinon le bruit de son estimation, et le filtre laissait des plaques.
			void AtrousVariance(NkVector<float32> &c, NkVector<float32> &v, const NkVector<float32> &nrm,
								const NkVector<float32> &z, int32 L, int32 H, int32 iter, float32 sigmaL,
								int32 variancePasses = 1, float32 planeTolerance = 0.f, float32 varianceFloor = 0.f,
								bool centeredSlope = false);
			// (31/12/2026) varianceFloor : l'arret sur la luminance ne descend pas sous cette part de la variance d'entree
			// prefiltree (0 = coupe, au bit) ; centeredSlope : la pente du poids de plan par difference centree quand les
			// deux differences s'accordent (faux = la plus petite des deux, le choix d'avant).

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
			constexpr int32 kDenoiseIndirectIterations = 5; ///< Nombre d'itérations du débruitage de l'indirect.
			constexpr float32 kDenoiseIndirectSigma = 4.f; ///< Tolérance du débruitage de l'indirect.
			constexpr int32 kDenoiseIndirectVariancePasses = 1;		///< passes de la gaussienne 3 x 3 sur la variance
			constexpr float32 kDenoiseIndirectPlaneTolerance = 0.f; ///< poids de plan (relatif) ; 0 = coupe
			// (31/12/2026) le plancher de variance de l'arret : 0 = coupe. Mesure sur le sejour (128 ech., contre 2048) : il efface
			// les salissures des zones planes (taches 17 px 0,56 -> 0,29 a 1 %) mais aussi la bande d'ombre douce au pied de la
			// poutre (le noyau devient unilateral pres de l'arete) : plafond 0,95 -> 1,48 a 1 %, 2,07 a 5 %. Pas par defaut.
			constexpr float32 kDenoiseIndirectVarianceFloor = 0.f; ///< plancher de variance de l'arret ; 0 = coupe
			// constexpr bool kDenoiseIndirectCenteredSlope = true; (31/12/2026) REFUTE : la pente centree ne change rien de
			// mesurable (poids de plan 5 pour mille : mur 3,00 contre 2,99, plafond 0,83 contre 0,82) ; gardee en option
			constexpr bool kDenoiseIndirectCenteredSlope = false; ///< pente centree du poids de plan (NK_DEBRUIT_PENTE_CENTREE=1)

			/// @brief Débruite une image en séparant le direct et l'indirect.
			/// @param rgb Reçoit l'image débruitée.
			/// @param dir Éclairement direct.
			/// @param alb Albédo.
			/// @param nrm Normales.
			/// @param z Profondeurs.
			/// @param var Variance du direct.
			/// @param varI Variance de l'indirect.
			/// @param L Largeur.
			/// @param H Hauteur.
			void Debruiter2(NkVector<float32> &rgb, const NkVector<float32> &dir, const NkVector<float32> &alb,
							const NkVector<float32> &nrm, const NkVector<float32> &z, const NkVector<float32> &var,
							const NkVector<float32> &varI, int32 L, int32 H);

			/// @brief Rendu dans des tampons (sert au banc et a NkTcRender)
			struct NkBuffers {
					/// @brief Sommes par pixel : couleur, albédo, normale, profondeur et carré de la luminance.
					NkVector<float32> sum, alb, nrm, z, luminance2;
					int32 spp = 0; ///< Nombre d'échantillons accumulés.
					/// @brief (13/11) la part DIRECTE (somme), le carre de la luminance INDIRECTE (somme) et le nombre
					/// d'echantillons DE CHAQUE PIXEL (l'echantillonnage adaptatif en donne moins aux pixels convergés)
					NkVector<float32> dir, li2, nb;
					/// @brief (18/12/2026) LE GRAIN PAR PAQUETS (NkTcSettings.adaptPacket) : l'etat de chaque
					/// pixel et le masque des pixels actifs ; vides sans lui (le chemin d'avant)
					NkVector<NkAdPixel> packets;
					NkVector<uint8> active; ///< Pixels encore à échantillonner.
			};

			/// @brief (13/11) UN PIXEL CONVERGE : au moins `adaptMin` echantillons, et l'erreur type de sa moyenne
			///        (luminance)
			/// sous `adaptSeuil` fois sa luminance -- un plancher `adaptFloor` (une fraction de la luminance moyenne
			/// de l'image, posee apres les premieres passes) pour que le noir ne reclame pas d'echantillons sans fin
			bool PixelConverge(const float32 *sum3, float32 luminance2, float32 nb, const NkTcSettings &r);

			/// @brief Ajoute une passe d'échantillons aux tampons.
			/// @param g La scène.
			/// @param cam Caméra.
			/// @param r Réglages.
			/// @param tb Tampons.
			/// @param sppPasse Échantillons de la passe.
			/// @param seed Graine.
			/// @param rays Compteur de rayons, complété.
			void Passe(const NkTracerScene &g, const NkTcCamera &cam, const NkTcSettings &r, NkBuffers &tb, int32 sppPasse,
					   int32 seed, uint64 &rays);

			/// @brief Prépare les tampons d'une image.
			/// @param tb Tampons.
			/// @param L Largeur.
			/// @param H Hauteur.
			void InitTampons(NkBuffers &tb, int32 L, int32 H);

			/// @brief moyenne ; variance de la moyenne (luminance)
			/// (13/11) le nombre d'echantillons DE CHAQUE PIXEL quand il est compte (echantillonnage adaptatif) ; la
			/// part DIRECTE (moyenne) et la variance de la moyenne de la luminance INDIRECTE
			void Moyennes(const NkBuffers &tb, int32 L, int32 H, NkVector<float32> &rgb, NkVector<float32> &alb,
						  NkVector<float32> &nrm, NkVector<float32> &z, NkVector<float32> &var, NkVector<float32> &dir,
						  NkVector<float32> &varI);

			// =====================================================================
			//  (17/11/2026) LE DEBRUITAGE TEMPOREL D'UNE SUITE D'IMAGES
			// =====================================================================
			/// @brief Le film clignotait : chaque image avait son bruit, debruite seul. La camera bouge, la scene
			///        glisse sous
			/// un motif de bruit colle a l'ecran (la graine est celle du pixel) et les taches du debruiteur se
			/// deforment
			/// d'une image a l'autre (mesure du 17/11, sejour en mouvement : 5,7 % des pixels plats changent de plus de
			/// 4 niveaux d'une image a l'autre au-dela du mouvement). La scene est IMMOBILE : le point vu par un pixel
			/// de l'image t l'etait a l'image t-1, ailleurs dans l'image. On le retrouve (profondeur du premier impact,
			/// camera precedente, quatre pixels voisins) et ses SOMMES s'ajoutent, ponderees, a celles du pixel : la
			/// meme moyenne, plus d'echantillons, un bruit attache au monde et plus a l'ecran.
			struct NkTracerCameraFrame {
					/// @brief Position de l'œil et ses trois axes.
					NkTracerV3 eye{0.f, 0.f, 0.f}, fw{0.f, 0.f, -1.f}, rt{1.f, 0.f, 0.f}, up{0.f, 1.f, 0.f};
					float32 th = 1.f, asp = 1.f; ///< Tangente du demi-champ et rapport largeur sur hauteur.
					int32 L = 0, H = 0; ///< Largeur et hauteur de l'image.
			};

			/// @brief le repere de Passe (le meme rayon que le nuanceur), au centre du pixel
			NkTracerCameraFrame Frame(const NkTcCamera &cam);

			/// @brief La direction du rayon d'un pixel.
			/// @param c Le repère de la caméra.
			/// @param x Abscisse en pixels.
			/// @param y Ordonnée.
			/// @return La direction.
			inline NkTracerV3 PixelRadius(const NkTracerCameraFrame &c, float32 x, float32 y) {
				const float32 px = (x + 0.5f) / (float32)c.L * 2.f - 1.f;
				const float32 py = 1.f - (y + 0.5f) / (float32)c.H * 2.f;
				return Norm(c.fw + c.rt * (px * c.th * c.asp) + c.up * (py * c.th));
			}

			/// @brief Ce que le débruitage temporel garde de l'image précédente.
			struct NkTracerHistory {
					bool valid = false; ///< Vrai si l'historique est utilisable.
					NkTcCamera cam; ///< Caméra de l'image gardée.
					NkBuffers tb; ///< Tampons de l'image gardée.
					int32 images = 0; ///< images melangees depuis la derniere chute
			};

			/// @brief L'historique temporel.
			/// @return L'historique.
			NkTracerHistory &Hist();

			constexpr float32 kZCiel = 1e3f;  ///< au-dela : le ciel (aZ = 1e4 dans le nuanceur) -- sans historique
			constexpr float32 kHistMax = 8.f; ///< l'historique compte au plus 8 fois les echantillons de l'image
			constexpr int32 kChannels = 15;	  ///< somme 3, albedo 3, normale 3, direct 3, lum2, li2, nb (z a part)

			/// @brief Lit les canaux d'un pixel.
			/// @param tb Tampons.
			/// @param q Indice du pixel.
			/// @param c Reçoit les canaux.
			inline void ReadChannels(const NkBuffers &tb, usize q, float32 *c) {
				for (int32 k = 0; k < 3; ++k) {
					c[k] = tb.sum[q * 3 + (usize)k];
					c[3 + k] = tb.alb[q * 3 + (usize)k];
					c[6 + k] = tb.nrm[q * 3 + (usize)k];
					c[9 + k] = tb.dir[q * 3 + (usize)k];
				}
				c[12] = tb.luminance2[q];
				c[13] = tb.li2[q];
				c[14] = tb.nb[q];
			}

			/// @brief Ajoute des canaux pondérés à un pixel.
			/// @param tb Tampons.
			/// @param i Indice du pixel.
			/// @param c Les canaux.
			/// @param a Poids.
			inline void AddChannels(NkBuffers &tb, usize i, const float32 *c, float32 a) {
				for (int32 k = 0; k < 3; ++k) {
					tb.sum[i * 3 + (usize)k] += a * c[k];
					tb.alb[i * 3 + (usize)k] += a * c[3 + k];
					tb.nrm[i * 3 + (usize)k] += a * c[6 + k];
					tb.dir[i * 3 + (usize)k] += a * c[9 + k];
				}
				tb.luminance2[i] += a * c[12];
				tb.li2[i] += a * c[13];
				tb.nb[i] += a * c[14];
			}

			/// @brief Le compte rendu de la reprojection temporelle.
			struct NkTemporalSummary {
					float32 shareWith = 0.f; ///< part des pixels (hors ciel) qui recoivent un historique
					float32 gain = 0.f; ///< echantillons d'historique / echantillons de l'image, en moyenne sur eux
			};

			/// @brief `cour` (les sommes de l'image, camera `cam`) recoit l'historique `h` (camera `camH`), au poids
			///        `poids`.
			/// `mutation` : la contre-epreuve du banc (le meme pixel, sans reprojection).
			NkTemporalSummary BlendHistory(const NkTcCamera &cam, const NkBuffers &h, const NkTcCamera &camH,
										 float32 weights, bool mutation, NkBuffers &cour);

			/// @brief un saut de camera (une coupe) : plus de 0,5 m, plus de 10 degres ou une autre focale --
			///        l'historique
			/// tombe
			bool SautCamera(const NkTcCamera &a, const NkTcCamera &b);

			/// @brief L'historique pour la vue `cam` : vrai si `sortie` (l'image + l'historique reprojete) remplace
			///        l'image.
			/// Sans `temporel`, l'historique tombe (une suite reprise plus tard ne melange pas une vieille image).
			bool Temporel(const NkTcCamera &cam, const NkTcSettings &r, const NkBuffers &image, NkBuffers &output);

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
			/// @brief Lit un nombre décimal simple d'une variable, avec point ou virgule.
			/// @param s Le texte.
			/// @param fallback Valeur si le texte manque.
			/// @return Le nombre.
			float32 SimpleReal(const char *s, float32 fallback);

			/// @brief (14/12, la fenetre) NK_TRACEUR_TEMPOREL_APRES_FENETRE=<K> (2 a 16) : au lieu de la moyenne
			///        glissante, la
			/// moyenne des K dernieres images debruitees, CHACUNE reprojetee UNE fois depuis sa propre camera. La
			/// moyenne glissante reprojette sa propre sortie a chaque image : l'interpolation bilineaire s'y empile (un
			/// flou qui grandit, ~0,8 px a 0,8) ; ici chaque image ancienne n'est interpolee qu'une fois, le flou ne
			/// s'accumule pas.
			constexpr int32 kWindowMax = 16;

			/// @brief L'historique du mélange temporel après débruitage.
			struct NkHistoryAfter {
					bool valid = false; ///< Vrai si l'historique est utilisable.
					NkTcCamera cam; ///< Caméra de l'image gardée.
					NkVector<float32> rgb, z, nrm; ///< Couleur, profondeur et normale de l'image gardée.
					int32 images = 0; ///< Nombre d'images accumulées.
					/// @brief la fenetre : les images debruitees d'avant (pas les sorties), la plus recente en [0]
					NkTcCamera camF[kWindowMax];
					/// @brief Couleur, profondeur et normale des dernières images.
					NkVector<float32> rgbF[kWindowMax], zF[kWindowMax], nrmF[kWindowMax];
					int32 nF = 0; ///< Nombre d'images dans la fenêtre.
			};

			/// @brief L'historique d'après débruitage.
			/// @return L'historique.
			NkHistoryAfter &HistAfter();

			/// @brief la valeur de l'image ancienne (hr, hz, hn ; camera p) au point X (normale nc) vu par le pixel (x,
			///        y) de
			/// la camera c, en bilineaire sur les quatre voisins qui voient le MEME point (memes tests que
			/// BlendHistory)
			/// ; faux si moins d'un quart du poids. `mutation` : le meme pixel, sans reprojection (la contre-epreuve).
			bool SamplePrevious(const NkTracerCameraFrame &p, int32 x, int32 y, const NkTracerV3 &X, const NkTracerV3 &nc,
								const NkVector<float32> &hr, const NkVector<float32> &hz, const NkVector<float32> &hn,
								bool mutation, NkTracerV3 &hv);

			/// @brief le poids d'une valeur ancienne `hv` contre la valeur de l'image `cv` : 1 dans la tolerance
			///        relative, puis
			/// tol/ecart
			inline float32 ToleranceWeight(const NkTracerV3 &cv, const NkTracerV3 &hv, float32 tol) {
				const float32 lc = Luminance(cv), lh = Luminance(hv);
				const float32 ec = Abs(lh - lc), t = tol * Max(lc, lh) + 1e-4f;
				return ec > t ? t / ec : 1.f;
			}

			/// @brief `rgb` (l'image debruitee, lineaire, camera `cam`, profondeur `z`, normales `nrm` de l'image)
			///        recoit
			/// l'historique ; rend la part des pixels (hors ciel) qui l'ont recu
			float32 SmoothAfter(const NkTcCamera &cam, float32 weights, NkVector<float32> &rgb,
								const NkVector<float32> &z, const NkVector<float32> &nrm, const NkVector<float32> *alb,
								bool logOnce);

			// (23/11/2026) LA BVH EN CACHE DISQUE (NK_TRACEUR_CACHE_BVH=<dossier>, opt-in). Construire est
			// mono-fil : 39 a 55 s pour la maison (7,3 M triangles), 406 s la machine chargee (la course OpenGL du -16,
			// tuee au delai). La BVH ne depend que des POSITIONS des triangles, dans l'ordre de la scene (et de
			// l'algorithme : kBvhVersion, a changer avec Construire). Le fichier bvh_<empreinte>_<n>.bin du dossier
			// garde `ordre` et `noeuds` tels que Construire les a laisses : relus, la meme BVH au bit pres (la meme
			// image). Relu, il est VERIFIE (en-tete, taille, ordre = une permutation, enfants et feuilles dans les
			// bornes) ; refuse, la BVH est reconstruite et le fichier reecrit. NK_TRACEUR_CACHE_BVH_MUTATION=1 (la
			// contre-epreuve) : l'ordre relu est abime -- la verification doit le refuser.
			constexpr uint32 kBvhMagique = 0x4856424Eu; ///< « NBVH »
			constexpr uint32 kBvhVersion = 1u; ///< Version du format du cache de l'arbre.

			/// @brief L'empreinte de la scène pour le cache de l'arbre.
			/// @param g La scène.
			/// @param nt Nombre de triangles.
			/// @return L'empreinte.
			uint64 BvhFingerprint(const NkTracerScene &g, usize nt);

			/// @brief Le chemin du fichier de cache de l'arbre.
			/// @param g La scène.
			/// @param nt Nombre de triangles.
			/// @param path Reçoit le chemin.
			/// @param cap Taille du tampon.
			/// @param fingerprint Reçoit l'empreinte.
			/// @return Vrai si un chemin est disponible.
			bool BvhCachePath(const NkTracerScene &g, usize nt, char *path, usize cap, uint64 *fingerprint);

			/// @brief Relit l'arbre de boîtes depuis le cache.
			/// @param g La scène.
			/// @param nt Nombre de triangles.
			/// @return Vrai si le cache a servi.
			bool ReadBvhCache(NkTracerScene &g, usize nt);

			/// @brief Écrit l'arbre de boîtes dans le cache.
			/// @param g La scène.
			/// @param nt Nombre de triangles.
			void WriteBvhCache(const NkTracerScene &g, usize nt);

			/// @brief (04/12/2026) LA CASE de la grille des lampes ou tombe p ; -1 hors de la grille (ou sans grille)
			int32 GridCell(const NkTracerScene &g, NkTracerV3 p);

			/// @brief (04/12/2026) la probabilite de la lampe `i` dans la liste de la case `c` (0 : absente)
			float32 QCase(const NkTracerScene &g, int32 c, int32 i);

			/// @brief (04/12/2026, film de la visite) LA GRILLE DES LAMPES. Le defaut mesure : dans les pieces de la
			/// maison (330 sources de jour, 68 700 lm), les candidates RIS sont tirees selon la PUISSANCE de toute la
			/// maison ; les lampes d'une petite piece en pesent ~1 % : elles sont rarement candidates, et la cible RIS
			/// (sans visibilite) choisit souvent une lampe d'une autre piece, dont le rayon d'ombre est bloque. Mur du
			/// dressing a 64 ech. : ecart type relatif par pixel 1,69, mediane |relatif| 0,91 ; OIDN en fait des taches
			/// (« aquarelle », Rodolf). ICI : une grille de cases (NK_TRACEUR_GRILLE_LAMPES=<cote, m>) sur la boite des
			/// sources (+3 m) ; pour chaque case, les 48 lampes de plus forte puissance / d2 au centre, leur VISIBILITE
			/// mesuree depuis 5 points de la case (rayons d'ombre vers le centre de la lampe), et les kGrK meilleures
			/// selon puissance / d2 x visibilite. Sans la variable : g.grille = false, aucune case, le tirage d'avant
			/// au
			/// bit pres.
			void LightGrid(NkTracerScene &g);

			/// @brief Prépare la scène : cartes, triangles, arbre et lampes.
			/// @param g La scène.
			/// @param mapsFolder Dossier des cartes.
			/// @return Faux en cas d'échec.
			bool PrepareInternal(NkTracerScene &g, const char *mapsFolder);
			/// @brief Un rectangle de portail de lumière.
			struct NkPortalRect {
					/// @brief Centre, deux demi-axes et normale.
					NkTracerV3 c{0.f, 0.f, 0.f}, U{0.f, 0.f, 0.f}, V{0.f, 0.f, 0.f}, n{0.f, 0.f, 0.f};
					float32 area = 0.f; ///< Aire.
			};

			/// @brief Un groupe de triangles de verre d'un même plan.
			struct NkGlassGroup {
					int32 root = -1, next = -1; ///< Racine du groupe et triangle suivant.
					NkTracerV3 n0{0.f, 0.f, 0.f}; ///< la normale du premier triangle (la cle du plan)
					float32 plan0 = 0.f;  ///< sa distance a l'origine
					float32 sumPlan = 0.f, area = 0.f; ///< Somme des décalages sur le plan et aire.
					float32 bmn[2] = {1e30f, 1e30f}, bmx[2] = {-1e30f, -1e30f}; ///< Bornes du groupe dans son plan.
			};

			/// @brief La racine d'un triangle dans la partition en groupes.
			/// @param parent La table des parents.
			/// @param a Le triangle.
			/// @return La racine.
			int32 FindRoot(NkVector<int32> &parent, int32 a);

			/// @brief Les deux axes d'un portail.
			/// @param n Normale.
			/// @param U Reçoit le premier axe.
			/// @param V Reçoit le second.
			void AxesPortail(NkTracerV3 n, NkTracerV3 &U, NkTracerV3 &V);

			/// @brief la part des 32 rayons partis de `o` dans l'hemisphere de `n` qui s'echappent vers le ciel (les
			///        vitres
			/// passent)
			float32 PartDuCiel(const NkTracerScene &g, NkTracerV3 o, NkTracerV3 n);

			/// @brief Trouve les vitres de la scène et en fait des portails.
			/// @param g La scène.
			/// @param output Reçoit les rectangles.
			void PortailsDeLaScene(const NkTracerScene &g, NkVector<NkPortalRect> &output);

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
			/// @brief Trouve les taches de soleil les plus fortes.
			/// @param g La scène.
			/// @param po Les portails.
			/// @param output Reçoit les rectangles des taches.
			/// @param eclair Reçoit leur éclairement.
			void TachesDeLaScene(const NkTracerScene &g, const NkVector<NkPortalRect> &po, NkVector<NkPortalRect> &output,
								 NkVector<float32> &eclair);

			/// @brief (06/12/2026) LA GRILLE DES PORTAILS VISIBLES (NK_TRACEUR_GRILLE_PORTAILS=<cote d'une case, m>,
			///        avec
			/// les portails ; la carte graphique seulement). Le diagnostic des tirages perdus (criteres_bloques.txt,
			/// B2)
			/// : 99,4 % des rayons d'ombre des portails de P8a sont arretes (un mur, ou dehors le terrain et les
			/// arbres)
			/// : le choix d'un portail pese son angle solide SANS la visibilite. Ici, par case d'une grille sur la
			/// boite
			/// des portails (+3 m) : les kGpT portails de plus fort poids au centre, puis la part des rayons qui
			/// s'echappent vers le ciel A TRAVERS chacun (5 points de la case x 4 points du portail ; les vitres
			/// passent, comme le rayon d'ombre du portail) ; les kGpK meilleurs selon poids x part, avec leur part. Le
			/// nuanceur (NK_GRILLE_PORTAILS) tire parmi eux selon PoidsPortail x part au vrai point ; un portail hors
			/// liste n'est trouve que par le rebond : jamais de biais.
			constexpr int32 kGpK = 16, kGpT = 32;

			/// @brief La grille qui dit quels portails éclairent chaque case.
			struct NkPortalGrid {
					float32 mn[3] = {0.f, 0.f, 0.f}; ///< Coin minimal de la grille.
					float32 side = 0.f; ///< 0 : aucune case (le nuanceur garde le tirage d'avant partout)
					int32 n[3] = {0, 0, 0}; ///< Nombre de cases par axe.
					NkVector<int32> idx;	///< ncases x kGpK, -1 : vide (les pleines d'abord)
					NkVector<float32> part; ///< la part du ciel vue a travers le portail depuis la case, 0 a 1
			};

			/// @brief Construit la grille des portails.
			/// @param g La scène.
			/// @param po Les portails.
			/// @param v Réglage lu dans l'environnement.
			/// @param gp Reçoit la grille.
			void PortalLightGrid(const NkTracerScene &g, const NkVector<NkPortalRect> &po, const char *v, NkPortalGrid &gp);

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
			constexpr int32 kGuR = 4;		///< points representatifs par case
			constexpr int32 kGuSondes = 64; ///< essais au plus dans la table hachee (GuideCase : 64)

			/// @brief La grille du guidage des chemins.
			struct NkGuideCases {
					float32 mn[3] = {0.f, 0.f, 0.f}; ///< Coin minimal de la grille de guidage.
					float32 side = 0.f; ///< Côté d'une case.
					int32 n[3] = {0, 0, 0}; ///< Nombre de cases par axe.
					int32 cap = 0; ///< places de la table (puissance de deux)
					int32 nCases = 0; ///< Nombre total de cases.
					NkVector<int32> k1, k2, ci; ///< la table : les deux cles et l'indice de la case (-1 : vide)
					NkVector<float32> pts;		///< par case, kGuR x (x, y, z, nx, ny, nz)
					NkVector<float32> weights;	///< par case, l'aire deja vue (le reservoir)
					float32 alpha = 0.5f; ///< Part des tirages guidés.
					bool mutation = false; ///< Vrai pour la contre-épreuve du banc.
					int32 essais = 8; ///< Nombre de places essayées dans la table.
					// (06/12/2026) LA FUITE A TRAVERS LES MURS : une case de 0,5 m melait, sous la meme
					// orientation, les points des DEUX faces d'un mur ou d'une dalle (x = 46,05 et 46,15 au mur de P8a
					// : la face arriere de l'autre cote, ses points DANS le mur). Le long de l'axe de son orientation,
					// la case est donc coupee en `fin` tranches (cote / fin = 6,25 cm a 0,5 m : plus mince qu'un mur) ;
					// les deux faces tombent dans deux cases. NK_TRACEUR_GUIDAGE_FUITE=1 : la cle d'avant (fin = 1), la
					// contre-epreuve ; le nuanceur suit (NK_GUIDAGE_FIN, Compiler de NkTracerGPU.cpp, lit la meme
					// variable).
					int32 end = 8; ///< Nombre de tranches d'une case selon la normale.
			};

			/// @brief La clé d'une case de guidage et d'un côté de normale.
			/// @param ix Case en X.
			/// @param iy Case en Y.
			/// @param iz Case en Z.
			/// @param cl Classe de la normale.
			/// @return La clé.
			inline uint32 GuideHash(int32 ix, int32 iy, int32 iz, int32 cl) {
				return ((uint32)ix * 73856093u) ^ ((uint32)iy * 19349663u) ^ ((uint32)iz * 83492791u) ^
					   ((uint32)cl * 2654435761u);
			}

			/// @brief la classe de la normale : l'axe dominant et son signe (0 +x, 1 -x, 2 +y, 3 -y, 4 +z, 5 -z), comme
			/// GuideCase
			inline int32 GuideClass(NkTracerV3 n) {
				const float32 ax = n.x < 0.f ? -n.x : n.x;
				const float32 ay = n.y < 0.f ? -n.y : n.y;
				const float32 az = n.z < 0.f ? -n.z : n.z;
				if (ax >= ay && ax >= az)
					return n.x >= 0.f ? 0 : 1;
				if (ay >= az)
					return n.y >= 0.f ? 2 : 3;
				return n.z >= 0.f ? 4 : 5;
			}

			/// @brief un reel lu dans une variable (signe, chiffres, point decimal ; tout autre caractere separe) ;
			///        avance `s`
			bool GuideReal(const char *&s, float32 &v);

			/// @brief Un nombre entre zéro et un tiré d'une clé.
			/// @param h La clé.
			/// @return Le nombre.
			inline float32 GuideRandom(uint64 h) {
				return (float32)(Blend(h) >> 40) * (1.f / 16777216.f);
			}

			/// @brief les cases du guide ; faux sans la variable ou sans surface dans la boite (aucun guide)
			bool GuideBuild(const NkTracerScene &g, NkGuideCases &gu);
			/// @brief sphere (icosaedre subdivise) de rayon R au centre c, normales sortantes
			void AddSphere(NkScArchviz &s, const float32 *c, float32 R, int32 mat, int32 subdiv);

			/// @brief moyenne de la radiance (non tonalisee) sur les pixels du centre (carre de cote 1/5)
			float32 CenterMean(const NkBuffers &tb, int32 L, int32 H);

			/// @brief L'épreuve du four blanc.
			/// @param verre Vrai pour du verre.
			/// @param mutation Vrai pour la contre-épreuve.
			/// @param spp Échantillons par pixel.
			/// @return Le résultat de l'épreuve.
			float32 Furnace(bool verre, bool mutation, int32 spp);

			/// @brief (10/11/2026) FOUR BLANC DU VERNIS : la sphere lambertienne BLANCHE vernie (poids `vernis`,
			///        paillettes
			/// `paill`) sous le ciel uniforme ; la moyenne sur presque tout le disque (les bords portent le
			/// Fresnel). Une base blanche rend deja presque tout : le vernis n'a rien a ajouter s'il retire a
			/// la base ce qu'il renvoie, et tout son albedo (~0,05) s'il ne le retire pas.
			float32 FurnaceVernis(float32 vernis, float32 paill, bool mutation, int32 spp);

			// (10/11/2026) LE MODE ARGILE : la sphere d'une matiere sous le ciel uniforme ET une source ponctuelle ;
			// les sommes de l'image (L x H x 3) dans `out`
			/// @brief Rend la sphère d'une matière sous un ciel uniforme et une source ponctuelle.
			/// @param m La matière.
			/// @param argile Vrai pour le mode argile.
			/// @param out Reçoit les sommes de l'image.
			void SphereArgile(const NkScMateriau &m, bool argile, NkVector<float32> &out);

			/// @brief L'épreuve du point posé sur un plan.
			/// @param spp Échantillons par pixel.
			/// @return La valeur mesurée.
			float32 PointOnPlane(int32 spp);

			/// @brief (28/12/2026) LE FOUR BLANC A PLUSIEURS REBONDS, PAR MODELE DE MATIERE. Les fours d'au-dessus
			/// regardent une sphere seule (convexe : une seule rencontre) ; ils ne disent rien d'un gain d'energie qui
			/// s'accumulerait de rebond en rebond. Ici, sous un ciel uniforme de radiance 1 et sans soleil, une matiere
			/// sans absorption (couleur 1) ne peut rendre PLUS que 1, quelle que soit la forme et quel que soit le
			/// nombre de rebonds ; et la radiance ne peut que monter avec les rebonds (chaque rebond ajoute une part
			/// positive). `creux` : trois spheres qui se touchent (les chemins rebondissent de l'une a l'autre) ; sinon
			/// la sphere seule.
			float32 FurnaceCase(const NkScMateriau &m, bool recess, int32 rebonds, bool mutation, int32 spp);

			/// @brief Rend le nombre d'echecs. Criteres, ecrits avant la mesure : (a) aucun cas sans absorption ne
			///        depasse 1,01
			/// ; (b) de 8 a 24 puis 64 rebonds la radiance ne baisse pas (a 0,005 pres, meme graine) ; (c) le diffus
			/// d'albedo 0,8 seul rend 0,8 a 4 % (la couche speculaire dielectrique). Contre-epreuve
			/// NK_FOUR_BLANC_MUTATION=1 : Lambert sans 1/pi (benchMutation), les cas diffus doivent depasser 1,01 et le
			/// banc rougir.
			int32 FurnaceBounces();
		} // namespace pt_interne

	} // namespace renderer
} // namespace nkentseu
