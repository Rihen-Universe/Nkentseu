// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKSWRAYTRACE_H__
#define __NKENTSEU_NKRHI_NKSWRAYTRACE_H__
// =============================================================================
// NkSWRayTrace.h : Ray-tracing CPU (Phase 4 BPR, fondation)
//
// Chemin de rendu ALTERNATIF au rasterizer, orienté qualité (« Best Preview
// Render » façon ZBrush) : rayons caméra → intersection Möller-Trumbore →
// shading Lambert + ombres portées (shadow rays). BVH et Monte-Carlo (ombres
// douces / AO) à venir ; ce premier jet est en brute-force + ombre dure.
//
// Références Scratchapixel (archive locale D:\Scratchapixel\markdown) :
//   - ray-tracing-rendering-a-triangle/moller-trumbore-ray-triangle-intersection
//   - ray-tracing-generating-camera-rays/generating-camera-rays
//   - introduction-to-shading/diffuse-lambertian-shading
//   - introduction-to-shading/ligth-and-shadows
//
// Auto-contenu : math vectoriel local (aucune dépendance NKMath) pour éviter
// tout couplage d'API. Périmètre strict : uniquement src/NKRHI/Software/.
// =============================================================================
/**
 * @file NkSWRayTrace.h
 * @brief Le lancer de rayons sur CPU du dorsal logiciel : triangles, BVH, ombres, occlusion ambiante, réflexions.
 * @note Tout est en ligne dans l'en-tête (espace nkentseu::swtrace), avec ses propres vecteurs V3. Le rendu se
 *       découpe par lignes sur NkThreadPool. Défaut connu : l'en-tête inclut <cmath>, <cstdio> et <cstdlib>.
 * @ingroup RHIModule
 */

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKThreading/NkThreadPool.h" // rendu multi-thread (par lignes)
#include "NKMath/NKMath.h"			  // caméra = matrices view/proj (convention NKRHI/Grid3D)
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace nkentseu {
	namespace swtrace {

		// ── Math vectoriel local (indépendant de NKMath) ─────────────────────────
		/**
		 * @struct V3
		 * @brief Un vecteur 3D de flottants, local au lancer de rayons (nul par défaut).
		 */
		struct NkV3 {
				float x = 0, y = 0, z = 0; ///< les trois composantes

				/// @brief Construit le vecteur nul.
				NkV3() {
				}

				/// @brief Construit un vecteur à partir de ses composantes.
				/// @param X Composante en x.
				/// @param Y Composante en y.
				/// @param Z Composante en z.
				NkV3(float X, float Y, float Z) : x(X), y(Y), z(Z) {
				}
		};

		/**
		 * @fn operator+
		 * @brief La somme de deux vecteurs.
		 * @param a Premier terme.
		 * @param b Second terme.
		 * @return a + b, composante par composante.
		 */
		static inline NkV3 operator+(const NkV3 &a, const NkV3 &b) {
			return NkV3(a.x + b.x, a.y + b.y, a.z + b.z);
		}

		/**
		 * @fn operator-
		 * @brief La différence de deux vecteurs.
		 * @param a Le vecteur de départ.
		 * @param b Le vecteur retranché.
		 * @return a - b, composante par composante.
		 */
		static inline NkV3 operator-(const NkV3 &a, const NkV3 &b) {
			return NkV3(a.x - b.x, a.y - b.y, a.z - b.z);
		}

		/**
		 * @fn operator*
		 * @brief Un vecteur multiplié par un nombre.
		 * @param a Le vecteur.
		 * @param s Le facteur.
		 * @return a * s.
		 */
		static inline NkV3 operator*(const NkV3 &a, float s) {
			return NkV3(a.x * s, a.y * s, a.z * s);
		}

		/**
		 * @fn Dot
		 * @brief Le produit scalaire.
		 * @param a Premier vecteur.
		 * @param b Second vecteur.
		 * @return a.x b.x + a.y b.y + a.z b.z.
		 */
		static inline float Dot(const NkV3 &a, const NkV3 &b) {
			return a.x * b.x + a.y * b.y + a.z * b.z;
		}

		/**
		 * @fn Cross
		 * @brief Le produit vectoriel.
		 * @param a Premier vecteur.
		 * @param b Second vecteur.
		 * @return a × b (repère direct).
		 */
		static inline NkV3 Cross(const NkV3 &a, const NkV3 &b) {
			return NkV3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
		}

		/**
		 * @fn Normalize
		 * @brief Le vecteur rendu unitaire.
		 * @param a Le vecteur.
		 * @return a / |a| ; `a` inchangé si sa longueur est sous 1e-8.
		 */
		static inline NkV3 Normalize(const NkV3 &a) {
			float l = sqrtf(Dot(a, a));
			return l > 1e-8f ? NkV3(a.x / l, a.y / l, a.z / l) : a;
		}

		/**
		 * @struct Ray
		 * @brief Un rayon : son origine `o` et sa direction `d` (unitaire).
		 */
		struct NkRay {
				NkV3 o, d; ///< origine et direction du rayon
		}; // origine, direction (normalisée)

		/**
		 * @struct Tri
		 * @brief Un triangle de la scène : trois sommets, une couleur (0 à 1) et une réflectivité (0 à 1).
		 */
		struct NkTri {
				NkV3 v0, v1, v2; ///< les trois sommets
				NkV3 color; ///< couleur du triangle
				float reflect = 0.f; ///< réflectivité, de 0 à 1
		}; // + réflectivité [0..1]

		// ── Intersection Möller-Trumbore ─────────────────────────────────────────
		// Retourne true + t (distance) si le rayon touche le triangle (t > tMin).
		/**
		 * @fn IntersectMT
		 * @brief L'intersection rayon-triangle de Möller et Trumbore, des deux côtés du triangle.
		 * @param r Le rayon.
		 * @param tri Le triangle.
		 * @param tMin La distance minimale acceptée (évite l'auto-intersection).
		 * @param tOut Reçoit la distance le long du rayon si le triangle est touché.
		 * @return Vrai si le rayon touche le triangle au-delà de tMin ; faux s'il le manque ou lui est parallèle.
		 */
		static inline bool IntersectMT(const NkRay &r, const NkTri &tri, float tMin, float &tOut) {
			const NkV3 e1 = tri.v1 - tri.v0;
			const NkV3 e2 = tri.v2 - tri.v0;
			const NkV3 p = Cross(r.d, e2);
			const float det = Dot(e1, p);
			if (fabsf(det) < 1e-8f)
				return false; // rayon parallèle
			const float invDet = 1.f / det;
			const NkV3 tv = r.o - tri.v0;
			const float u = Dot(tv, p) * invDet;
			if (u < 0.f || u > 1.f)
				return false;
			const NkV3 q = Cross(tv, e1);
			const float v = Dot(r.d, q) * invDet;
			if (v < 0.f || u + v > 1.f)
				return false;
			const float t = Dot(e2, q) * invDet;
			if (t <= tMin)
				return false;
			tOut = t;
			return true;
		}

		// ── Accélération BVH (median split) ──────────────────────────────────────
		// Réf. Scratchapixel : ray-tracing-polygon-mesh/* (acceleration structures).
		/**
		 * @fn AxisVal
		 * @brief Une composante d'un vecteur par son numéro d'axe.
		 * @param v Le vecteur.
		 * @param a 0 pour x, 1 pour y, toute autre valeur pour z.
		 * @return La composante.
		 */
		static inline float AxisVal(const NkV3 &v, int a) {
			return a == 0 ? v.x : (a == 1 ? v.y : v.z);
		}

		/**
		 * @struct AABB
		 * @brief Une boîte alignée sur les axes, vide au départ (lo à +1e30, hi à -1e30).
		 */
		struct NkAABB {
				NkV3 lo{1e30f, 1e30f, 1e30f}; ///< coin minimal ; très grand tant que la boîte est vide
				NkV3 hi{-1e30f, -1e30f, -1e30f}; ///< coin maximal ; très petit tant que la boîte est vide

				/**
				 * @fn Grow
				 * @brief Agrandit la boîte pour contenir un point.
				 * @param p Le point.
				 */
				void Grow(const NkV3 &p) {
					lo.x = p.x < lo.x ? p.x : lo.x;
					lo.y = p.y < lo.y ? p.y : lo.y;
					lo.z = p.z < lo.z ? p.z : lo.z;
					hi.x = p.x > hi.x ? p.x : hi.x;
					hi.y = p.y > hi.y ? p.y : hi.y;
					hi.z = p.z > hi.z ? p.z : hi.z;
				}
		};

		// Slab test : retourne tNear (>=0, clampé) si la boîte est touchée avant tMax, sinon -1.
		/**
		 * @fn RayAABB
		 * @brief Le test rayon-boîte par les plans (« slab test »).
		 * @param o L'origine du rayon.
		 * @param invD L'inverse de chaque composante de la direction.
		 * @param lo Le coin minimal de la boîte.
		 * @param hi Le coin maximal de la boîte.
		 * @param tMax La distance au-delà de laquelle on ne cherche plus.
		 * @return La distance d'entrée (0 si l'origine est dedans) si la boîte est touchée avant tMax, sinon -1.
		 */
		static inline float RayAABB(const NkV3 &o, const NkV3 &invD, const NkV3 &lo, const NkV3 &hi, float tMax) {
			float t1 = (lo.x - o.x) * invD.x, t2 = (hi.x - o.x) * invD.x;
			float tmin = fminf(t1, t2), tmax = fmaxf(t1, t2);
			t1 = (lo.y - o.y) * invD.y;
			t2 = (hi.y - o.y) * invD.y;
			tmin = fmaxf(tmin, fminf(t1, t2));
			tmax = fminf(tmax, fmaxf(t1, t2));
			t1 = (lo.z - o.z) * invD.z;
			t2 = (hi.z - o.z) * invD.z;
			tmin = fmaxf(tmin, fminf(t1, t2));
			tmax = fminf(tmax, fmaxf(t1, t2));
			if (tmax >= fmaxf(tmin, 0.f) && tmin < tMax)
				return tmin < 0.f ? 0.f : tmin;
			return -1.f;
		}

		/**
		 * @struct BVHNode
		 * @brief Un nœud du BVH : sa boîte, sa plage dans BVH::idx, et ses deux enfants.
		 * @note Une feuille a left == right == -1 et count > 0 ; un nœud interne a count == 0.
		 */
		struct NkBVHNode {
				NkV3 lo, hi; ///< coins minimal et maximal de la boîte
				/// @brief plage dans NkBVH::idx (start, count) et enfants (left, right ; -1 pour une feuille)
				int start, count, left, right;
		};

		/**
		 * @struct BVH
		 * @brief Une hiérarchie de boîtes englobantes sur un tableau de triangles, coupée à la médiane.
		 * @note Ne possède pas les triangles : `tris` doit vivre aussi longtemps que le BVH. La lecture (Closest,
		 *       Any) est sûre depuis plusieurs fils ; Build ne l'est pas.
		 */
		struct NkBVH {
				const NkTri *triangles = nullptr; ///< les triangles, non possédés
				int n = 0; ///< nombre de triangles
				NkVector<int> idx; ///< indices des triangles, rangés par nœud
				NkVector<NkBVHNode> nodes; ///< les nœuds ; la racine est le premier

				/**
				 * @fn Centroid
				 * @brief Le centre de gravité d'un triangle.
				 * @param t L'indice du triangle dans `tris`.
				 * @return La moyenne de ses trois sommets.
				 */
				NkV3 Centroid(int t) const {
					const NkTri &tr = triangles[t];
					return NkV3((tr.v0.x + tr.v1.x + tr.v2.x) / 3.f, (tr.v0.y + tr.v1.y + tr.v2.y) / 3.f,
							  (tr.v0.z + tr.v1.z + tr.v2.z) / 3.f);
				}

				/**
				 * @fn Subdivide
				 * @brief Construit récursivement le nœud de la plage [start, start + count) de `idx`.
				 * @param start Le début de la plage.
				 * @param count Le nombre de triangles ; 2 ou moins : feuille.
				 * @return L'indice du nœud créé dans `nodes`.
				 * @note Coupe au milieu de la boîte des centres, sur son axe le plus long ; une coupe vide se rabat
				 *       sur la moitié du compte.
				 */
				int Subdivide(int start, int count) {
					const int nodeIdx = (int)nodes.Size();
					NkAABB b, cb;
					for (int i = 0; i < count; ++i) {
						const NkTri &tr = triangles[idx[start + i]];
						b.Grow(tr.v0);
						b.Grow(tr.v1);
						b.Grow(tr.v2);
						cb.Grow(Centroid(idx[start + i]));
					}
					NkBVHNode node;
					node.lo = b.lo;
					node.hi = b.hi;
					node.start = start;
					node.count = count;
					node.left = -1;
					node.right = -1;
					nodes.PushBack(node);
					if (count <= 2)
						return nodeIdx; // feuille

					const NkV3 ext = cb.hi - cb.lo;
					const int axis = (ext.x > ext.y) ? ((ext.x > ext.z) ? 0 : 2) : ((ext.y > ext.z) ? 1 : 2);
					const float split = (AxisVal(cb.lo, axis) + AxisVal(cb.hi, axis)) * 0.5f;

					int i = start, j = start + count - 1;
					while (i <= j) {
						if (AxisVal(Centroid(idx[i]), axis) < split)
							++i;
						else {
							const int tmp = idx[i];
							idx[i] = idx[j];
							idx[j] = tmp;
							--j;
						}
					}
					int leftCount = i - start;
					if (leftCount == 0 || leftCount == count)
						leftCount = count / 2; // fallback médian
					const int L = Subdivide(start, leftCount);
					const int R = Subdivide(start + leftCount, count - leftCount);
					nodes[nodeIdx].count = 0;
					nodes[nodeIdx].left = L;
					nodes[nodeIdx].right = R;
					return nodeIdx;
				}

				/**
				 * @fn Build
				 * @brief (Re)construit le BVH sur un tableau de triangles.
				 * @param t Les triangles (non copiés : doivent survivre au BVH).
				 * @param cnt Leur nombre ; 0 ou moins : BVH vide.
				 */
				void Build(const NkTri *t, int cnt) {
					triangles = t;
					n = cnt;
					idx.Clear();
					nodes.Clear();
					if (cnt <= 0)
						return;
					for (int i = 0; i < cnt; ++i)
						idx.PushBack(i);
					Subdivide(0, cnt);
				}

				/**
				 * @fn Closest
				 * @brief Le triangle le plus proche touché par un rayon.
				 * @param r Le rayon.
				 * @param tMin La distance minimale acceptée.
				 * @param tBest Reçoit la distance du plus proche (1e30 si aucun).
				 * @return L'indice du triangle dans `tris`, -1 si aucun.
				 * @note Pile de parcours de 64 : au-delà de 62 entrées, les enfants ne sont plus visités (limite
				 * connue).
				 */
				int Closest(const NkRay &r, float tMin, float &tBest) const {
					tBest = 1e30f;
					int hit = -1;
					if (nodes.Empty())
						return -1;
					const NkV3 invD(1.f / r.d.x, 1.f / r.d.y, 1.f / r.d.z);
					int stack[64];
					int sp = 0;
					stack[sp++] = 0;
					while (sp > 0) {
						const NkBVHNode &nd = nodes[stack[--sp]];
						if (RayAABB(r.o, invD, nd.lo, nd.hi, tBest) < 0.f)
							continue;
						if (nd.count > 0) {
							for (int i = 0; i < nd.count; ++i) {
								const int ti = idx[nd.start + i];
								float t;
								if (IntersectMT(r, triangles[ti], tMin, t) && t < tBest) {
									tBest = t;
									hit = ti;
								}
							}
						} else if (sp < 62) {
							stack[sp++] = nd.left;
							stack[sp++] = nd.right;
						}
					}
					return hit;
				}

				/**
				 * @fn Any
				 * @brief Dit si un triangle quelconque coupe le rayon entre tMin et maxT (rayon d'ombre).
				 * @param r Le rayon.
				 * @param tMin La distance minimale acceptée.
				 * @param maxT La distance maximale (la lumière, par exemple).
				 * @return Vrai au premier triangle trouvé.
				 */
				bool Any(const NkRay &r, float tMin, float maxT) const {
					if (nodes.Empty())
						return false;
					const NkV3 invD(1.f / r.d.x, 1.f / r.d.y, 1.f / r.d.z);
					int stack[64];
					int sp = 0;
					stack[sp++] = 0;
					while (sp > 0) {
						const NkBVHNode &nd = nodes[stack[--sp]];
						if (RayAABB(r.o, invD, nd.lo, nd.hi, maxT) < 0.f)
							continue;
						if (nd.count > 0) {
							for (int i = 0; i < nd.count; ++i) {
								const int ti = idx[nd.start + i];
								float t;
								if (IntersectMT(r, triangles[ti], tMin, t) && t < maxT)
									return true;
							}
						} else if (sp < 62) {
							stack[sp++] = nd.left;
							stack[sp++] = nd.right;
						}
					}
					return false;
				}
		};

		/**
		 * @fn TriNormal
		 * @brief La normale géométrique d'un triangle.
		 * @param t Le triangle.
		 * @return (v1 - v0) × (v2 - v0), rendue unitaire (sens donné par l'ordre des sommets).
		 */
		static inline NkV3 TriNormal(const NkTri &t) {
			return Normalize(Cross(t.v1 - t.v0, t.v2 - t.v0));
		}

		/**
		 * @fn Clamp01
		 * @brief Borne un nombre à [0, 1].
		 * @param v La valeur.
		 * @return v ramené dans [0, 1].
		 */
		static inline float Clamp01(float v) {
			return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
		}

		// Base orthonormale (t,b) autour de n (Frisvad simplifié)
		/**
		 * @fn Basis
		 * @brief Une base orthonormale (t, b) autour d'une normale.
		 * @param n La normale, unitaire.
		 * @param t Reçoit la tangente.
		 * @param b Reçoit la bitangente n × t.
		 */
		static inline void Basis(const NkV3 &n, NkV3 &t, NkV3 &b) {
			if (fabsf(n.x) > fabsf(n.z))
				t = Normalize(NkV3(-n.y, n.x, 0.f));
			else
				t = Normalize(NkV3(0.f, -n.z, n.y));
			b = Cross(n, t);
		}

		// Softness de l'ombre : rayon angulaire du disque de lumière (tan). 0 = ombre dure.
		// Plus grand ⇒ pénombre plus large. ~0.09 ≈ soleil « doux ».
		// ── Réglages de qualité d'échantillonnage : preset Full (still) ou Live (rapide) ──
		/**
		 * @struct Quality
		 * @brief Les réglages d'échantillonnage : rayons d'ombre, largeur de pénombre, rayons d'occlusion, portée de
		 *        l'occlusion, rebonds de réflexion.
		 * @note Les valeurs par défaut sont celles de Full().
		 */
		struct NkQuality {
				int shadow = 32;	   ///< rayons d'ombre douce (Monte-Carlo)
				float coneTan = 0.09f; ///< rayon angulaire de la lumière (largeur de pénombre)
				int ao = 16;		   ///< rayons d'ambient occlusion
				float aoRadius = 1.6f; ///< portée de l'AO
				int maxDepth = 2;	   ///< rebonds de réflexion

				/**
				 * @fn Full
				 * @brief Le préréglage pour une image fixe.
				 * @return 32 rayons d'ombre, 16 d'occlusion, 2 rebonds.
				 */
				static NkQuality Full() {
					return NkQuality{};
				}

				/**
				 * @fn Live
				 * @brief Le préréglage rapide, pour un aperçu interactif.
				 * @return 10 rayons d'ombre, 8 d'occlusion, 1 rebond.
				 */
				static NkQuality Live() {
					NkQuality q;
					q.shadow = 10;
					q.ao = 8;
					q.maxDepth = 1;
					return q;
				}
		};

		// ── Ambient occlusion Monte-Carlo (hémisphère cosinus, spirale Vogel) ────
		// Assombrit les creux/contacts (rayons bloqués par géométrie proche).
		/**
		 * @fn AmbientOcclusion
		 * @brief L'occlusion ambiante en un point : la part des rayons de l'hémisphère qui ne rencontrent rien.
		 * @param p Le point de surface.
		 * @param nrm Sa normale, unitaire.
		 * @param bvh La scène.
		 * @param q Le nombre de rayons (q.ao) et leur portée (q.aoRadius).
		 * @return De 0 (tout bouché) à 1 (rien) ; 1 si q.ao vaut 0. Motif fixe (spirale de Vogel) : déterministe.
		 */
		static inline float AmbientOcclusion(const NkV3 &p, const NkV3 &nrm, const NkBVH &bvh, const NkQuality &q) {
			if (q.ao <= 0)
				return 1.f;
			NkV3 t, b;
			Basis(nrm, t, b);
			int occ = 0;
			for (int k = 0; k < q.ao; ++k) {
				const float rr = sqrtf((k + 0.5f) / q.ao);
				const float th = (float)k * 2.3999632f;
				const float dz = sqrtf(1.f - rr * rr); // pondération cosinus
				const NkV3 dir = Normalize(t * (rr * cosf(th)) + b * (rr * sinf(th)) + nrm * dz);
				NkRay ar;
				ar.o = p + nrm * 1e-3f;
				ar.d = dir;
				if (bvh.Any(ar, 1e-3f, q.aoRadius))
					++occ;
			}
			return 1.f - (float)occ / (float)q.ao;
		}

		// ── Shading : Lambert + OMBRES DOUCES (Monte-Carlo, disque de lumière) ────
		// Réf. Scratchapixel : monte-carlo-methods-in-practice/monte-carlo-methods,
		//                      introduction-to-lighting/* (lumières surfaciques).
		/**
		 * @fn Shade
		 * @brief La couleur d'un point : Lambert, ombre douce vers un disque de lumière, et occlusion ambiante.
		 * @param hitP Le point touché.
		 * @param nrm Sa normale, tournée vers le rayon.
		 * @param albedo La couleur du triangle.
		 * @param lightDir La direction DANS laquelle va la lumière (le point regarde vers -lightDir).
		 * @param bvh La scène.
		 * @param q Les réglages d'échantillonnage.
		 * @return La couleur, chaque composante bornée à [0, 1] ; ambiante fixe de 0,28.
		 */
		static inline NkV3 Shade(const NkV3 &hitP, const NkV3 &nrm, const NkV3 &albedo, const NkV3 &lightDir, const NkBVH &bvh,
							   const NkQuality &q) {
			const NkV3 toLight = Normalize(lightDir * -1.f); // direction VERS la lumière
			float ndl = Dot(nrm, toLight);
			if (ndl < 0.f)
				ndl = 0.f;

			// Visibilité douce : N shadow rays vers un disque angulaire autour de la lumière.
			// Motif fixe en spirale de Vogel (golden angle) → pénombre lisse, sans bruit.
			float shadow = 1.f;
			if (ndl > 0.f && q.shadow > 0) {
				NkV3 tt, bb;
				Basis(toLight, tt, bb);
				int occ = 0;
				for (int k = 0; k < q.shadow; ++k) {
					const float rr = sqrtf((k + 0.5f) / q.shadow);
					const float th = (float)k * 2.3999632f; // golden angle
					const float dx = rr * cosf(th) * q.coneTan;
					const float dy = rr * sinf(th) * q.coneTan;
					NkRay sr;
					sr.o = hitP + nrm * 1e-3f;
					sr.d = Normalize(toLight + tt * dx + bb * dy);
					if (bvh.Any(sr, 1e-3f, 1e30f))
						++occ;
				}
				shadow = 1.f - (float)occ / (float)q.shadow;
			}
			const float ao = AmbientOcclusion(hitP, nrm, bvh, q);
			const float ambient = 0.28f;
			const float diff = ambient * ao + (1.f - ambient) * ndl * shadow;
			return NkV3(Clamp01(albedo.x * diff), Clamp01(albedo.y * diff), Clamp01(albedo.z * diff));
		}

		// ── Tracé récursif : diffus + RÉFLEXIONS (Whitted) modulées par Fresnel-Schlick ──
		// Réf. Scratchapixel : introduction-to-ray-tracing/adding-reflection-and-refraction,
		//                      introduction-to-shading/reflection-refraction-fresnel.
		/**
		 * @fn TraceRay
		 * @brief La couleur vue le long d'un rayon, avec réflexions récursives pondérées par Fresnel-Schlick.
		 * @param r Le rayon.
		 * @param bvh La scène.
		 * @param triangles Les triangles du BVH.
		 * @param lightDir La direction dans laquelle va la lumière.
		 * @param sky La couleur rendue quand rien n'est touché.
		 * @param depth Le rebond courant (0 pour un rayon caméra).
		 * @param q Les réglages ; la récursion s'arrête à q.maxDepth.
		 * @return La couleur.
		 */
		static NkV3 TraceRay(const NkRay &r, const NkBVH &bvh, const NkTri *triangles, const NkV3 &lightDir, const NkV3 &sky,
						   int depth, const NkQuality &q) {
			float t;
			const int hit = bvh.Closest(r, 1e-3f, t);
			if (hit < 0)
				return sky;

			const NkV3 hp = r.o + r.d * t;
			NkV3 nrm = TriNormal(triangles[hit]);
			if (Dot(nrm, r.d) > 0.f)
				nrm = nrm * -1.f;

			NkV3 col = Shade(hp, nrm, triangles[hit].color, lightDir, bvh, q);

			const float refl = triangles[hit].reflect;
			if (refl > 0.f && depth < q.maxDepth) {
				float cosI = -Dot(r.d, nrm);
				if (cosI < 0.f)
					cosI = 0.f;
				const float fres = refl + (1.f - refl) * powf(1.f - cosI, 5.f); // Schlick
				NkRay rr;
				rr.d = Normalize(r.d - nrm * (2.f * Dot(r.d, nrm))); // réflexion
				rr.o = hp + nrm * 1e-3f;
				const NkV3 rc = TraceRay(rr, bvh, triangles, lightDir, sky, depth + 1, q);
				col = col * (1.f - fres) + rc * fres;
			}
			return col;
		}

		// ── Rendu plein cadre (pinhole camera) → buffer RGBA8 (row-major, top-down) ──
		// Caméra = matrices view/proj (convention NKRHI). Rayons reconstruits par inverse
		// view-proj (comme Tools/Grid3D). Fonctionne pour perspective ET orthographique.
		/**
		 * @fn RenderScene
		 * @brief Rend une scène entière par lancer de rayons dans une image RGBA8 (ou BGRA8).
		 * @param out L'image de sortie, W × H × 4 octets, ligne par ligne de haut en bas.
		 * @param W Sa largeur en pixels.
		 * @param H Sa hauteur en pixels.
		 * @param view La matrice de vue (convention NKRHI).
		 * @param proj La matrice de projection, perspective ou orthographique.
		 * @param triangles Les triangles de la scène.
		 * @param n Leur nombre.
		 * @param lightDir La direction dans laquelle va la lumière.
		 * @param skyColor La couleur du fond.
		 * @param q Les réglages d'échantillonnage.
		 * @param bgra Vrai pour écrire en BGRA (image de présentation Windows).
		 * @note Construit un BVH à chaque appel, puis traite une ligne par tâche sur le NkThreadPool global (lecture
		 *       seule, sans verrou). NK_SW_RT_NOMT=1 (lue une fois) force un seul fil.
		 */
		static inline void RenderScene(uint8 *out, int W, int H, const math::NkMat4f &view, const math::NkMat4f &proj,
									   const NkTri *triangles, int n, const NkV3 &lightDir, const NkV3 &skyColor,
									   const NkQuality &q = NkQuality{},
									   bool bgra = false) // bgra: backbuffer natif Windows
		{
			const math::NkMat4f invVP = (proj * view).Inverse(); // NDC → monde

			// Construction du BVH (une fois) → toutes les intersections passent par lui.
			NkBVH bvh;
			bvh.Build(triangles, n);

			// Une ligne d'image = une tâche. Pixels indépendants + BVH read-only → sans verrou.
			auto renderRow = [&](int y) {
				for (int x = 0; x < W; ++x) {
					const float ndcX = 2.f * ((x + 0.5f) / W) - 1.f;
					const float ndcY = 1.f - 2.f * ((y + 0.5f) / H);
					const math::NkVec3f wn = invVP.TransformPoint(math::NkVec3f(ndcX, ndcY, -1.f)); // near
					const math::NkVec3f wf = invVP.TransformPoint(math::NkVec3f(ndcX, ndcY, 1.f));	// far
					NkRay r;
					r.o = NkV3(wn.x, wn.y, wn.z);
					r.d = Normalize(NkV3(wf.x - wn.x, wf.y - wn.y, wf.z - wn.z));

					const NkV3 c = TraceRay(r, bvh, triangles, lightDir, skyColor, 0, q);
					uint8 *o = out + ((usize)y * W + x) * 4u;
					const uint8 R = (uint8)(Clamp01(c.x) * 255.f + .5f), G = (uint8)(Clamp01(c.y) * 255.f + .5f),
								B = (uint8)(Clamp01(c.z) * 255.f + .5f);
					if (bgra) {
						o[0] = B;
						o[1] = G;
						o[2] = R;
						o[3] = 255u;
					} // ordre natif GDI
					else {
						o[0] = R;
						o[1] = G;
						o[2] = B;
						o[3] = 255u;
					}
				}
			};

			static const bool s_rtNoMT = []() {
				const char *e = std::getenv("NK_SW_RT_NOMT");
				return e && e[0] == '1';
			}();
			threading::NkThreadPool &pool = threading::NkThreadPool::GetGlobal();
			if (!s_rtNoMT && pool.GetNumWorkers() > 1) {
				const nk_size grain = (nk_size)((uint32)H / (pool.GetNumWorkers() * 4u) + 1u);
				pool.ParallelFor((nk_size)H,
								 [&](nk_size yy) {
									 // Une ligne par tâche.
									 renderRow((int)yy);
								 },
								 grain);
				pool.Join();
			} else {
				for (int y = 0; y < H; ++y)
					renderRow(y);
			}
		}

		// ── Scène de démo BPR (sol réfléchissant + cube + sphère) → nb de triangles ──
		/**
		 * @fn BuildDemoScene
		 * @brief Remplit la scène de démonstration : un sol réfléchissant, un cube rouge, une sphère bleue.
		 * @param triangles Le tableau à remplir.
		 * @param cap Sa capacité en triangles ; ce qui dépasse est omis.
		 * @return Le nombre de triangles écrits (1 550 si la capacité suffit).
		 */
		static inline int BuildDemoScene(NkTri *triangles, int cap) {
			auto pushQuad = [](NkTri *t, int &k, int c, NkV3 a, NkV3 b, NkV3 cc, NkV3 d, NkV3 col, float refl = 0.f) {
				if (k + 2 > c)
					return;
				t[k++] = {a, b, cc, col, refl};
				t[k++] = {a, cc, d, col, refl};
			};
			int n = 0;
			const NkV3 g(0.75f, 0.75f, 0.78f);
			pushQuad(triangles, n, cap, NkV3(-6, 0, -6), NkV3(6, 0, -6), NkV3(6, 0, 6), NkV3(-6, 0, 6), g, 0.25f);
			const float m = -0.7f, p = 0.7f, y0 = 0.3f, y1 = 1.7f;
			const NkV3 rc(0.85f, 0.22f, 0.18f);
			pushQuad(triangles, n, cap, NkV3(m, y1, m), NkV3(p, y1, m), NkV3(p, y1, p), NkV3(m, y1, p), rc);
			pushQuad(triangles, n, cap, NkV3(m, y0, p), NkV3(p, y0, p), NkV3(p, y0, m), NkV3(m, y0, m), rc);
			pushQuad(triangles, n, cap, NkV3(m, y0, p), NkV3(m, y1, p), NkV3(p, y1, p), NkV3(p, y0, p), rc);
			pushQuad(triangles, n, cap, NkV3(p, y0, m), NkV3(p, y1, m), NkV3(m, y1, m), NkV3(m, y0, m), rc);
			pushQuad(triangles, n, cap, NkV3(m, y0, m), NkV3(m, y1, m), NkV3(m, y1, p), NkV3(m, y0, p), rc);
			pushQuad(triangles, n, cap, NkV3(p, y0, p), NkV3(p, y1, p), NkV3(p, y1, m), NkV3(p, y0, m), rc);
			const float PI = 3.14159265f;
			const NkV3 sc(2.3f, 1.0f, -0.2f);
			const float rad = 1.0f;
			const NkV3 sb(0.20f, 0.45f, 0.85f);
			const int STK = 24, SLI = 32;
			auto sp = [&](float th, float ph) {
				return NkV3(sc.x + rad * sinf(th) * cosf(ph), sc.y + rad * cosf(th), sc.z + rad * sinf(th) * sinf(ph));
			};
			for (int i = 0; i < STK; ++i) {
				const float t0 = PI * i / STK, t1 = PI * (i + 1) / STK;
				for (int j = 0; j < SLI; ++j) {
					const float p0 = 2 * PI * j / SLI, p1 = 2 * PI * (j + 1) / SLI;
					pushQuad(triangles, n, cap, sp(t0, p0), sp(t1, p0), sp(t1, p1), sp(t0, p1), sb, 0.4f);
				}
			}
			return n;
		}

		// ── Rendu BPR LIVE dans le backbuffer (ordre natif), caméra orbitale animée ──
		// Utilisé par le device software quand NK_SW_RT=1 : chaque Present ray-trace la scène.
		/**
		 * @fn RenderLive
		 * @brief Rend la scène de démonstration en qualité Live, caméra en orbite lente ; appelé à chaque Present
		 *        du périphérique logiciel quand NK_SW_RT=1.
		 * @param backbuf L'image de présentation, W × H × 4 octets (nulle : rien).
		 * @param W Sa largeur.
		 * @param H Sa hauteur.
		 * @param frame Le numéro d'image, qui fait tourner la caméra.
		 * @param bgra Vrai pour écrire en BGRA.
		 * @note Garde la scène dans un tableau statique : un seul appelant à la fois.
		 */
		static inline void RenderLive(uint8 *backbuf, int W, int H, uint32 frame, bool bgra) {
			if (!backbuf || W <= 0 || H <= 0)
				return;
			static NkTri triangles[4096];
			const int n = BuildDemoScene(triangles, 4096);
			const float ang = (float)frame * 0.01f; // orbite lente
			const float R = 6.5f;
			const math::NkVec3f eye(sinf(ang) * R + 0.9f, 3.2f, cosf(ang) * R);
			const math::NkMat4f view =
				math::NkMat4f::LookAt(eye, math::NkVec3f(0.9f, 0.8f, -0.1f), math::NkVec3f(0.f, 1.f, 0.f));
			const math::NkMat4f proj =
				math::NkMat4f::Perspective(math::NkAngle(45.f), (float)W / (float)H, 0.1f, 100.f);
			const NkV3 lightDir = Normalize(NkV3(-0.6f, -1.0f, -0.4f));
			RenderScene(backbuf, W, H, view, proj, triangles, n, lightDir, NkV3(0.55f, 0.75f, 0.95f), NkQuality::Live(),
						bgra);
		}

		// ── Self-test : ray-trace une scène (sol + cube + ombre) → fichier PPM ────
		// Déclenché par NK_SW_RT_TEST=1. Valide la fondation ray-tracing.
		/**
		 * @fn SelfTest
		 * @brief Rend la scène de démonstration en qualité Full (640 × 360) et l'écrit en PPM (P6).
		 * @param ppmPath Le chemin du fichier écrit ; s'il ne s'ouvre pas, rien n'est écrit, sans erreur.
		 * @note Déclenché par NK_SW_RT_TEST=1. Tampons statiques : un seul appelant à la fois.
		 */
		static inline void SelfTest(const char *ppmPath) {
			static NkTri triangles[4096];
			const int n = BuildDemoScene(triangles, 4096);

			const int W = 640, H = 360;
			static uint8 buf[W * H * 4];
			const math::NkVec3f eye(4.2f, 3.2f, 6.2f);
			const math::NkMat4f view =
				math::NkMat4f::LookAt(eye, math::NkVec3f(0.9f, 0.8f, -0.1f), math::NkVec3f(0.f, 1.f, 0.f));
			const math::NkMat4f proj =
				math::NkMat4f::Perspective(math::NkAngle(45.f), (float)W / (float)H, 0.1f, 100.f);
			const NkV3 lightDir = Normalize(NkV3(-0.6f, -1.0f, -0.4f)); // descendante, vers -x/-z
			RenderScene(buf, W, H, view, proj, triangles, n, lightDir, NkV3(0.55f, 0.75f, 0.95f), NkQuality::Full(), false);

			// Écriture PPM (P6) : format trivial, test uniquement
			FILE *f = fopen(ppmPath, "wb");
			if (!f)
				return;
			fprintf(f, "P6\n%d %d\n255\n", W, H);
			for (int i = 0; i < W * H; ++i)
				fwrite(buf + i * 4, 1, 3, f); // RGB
			fclose(f);
		}

	} // namespace swtrace
} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKSWRAYTRACE_H__
