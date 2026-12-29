#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKSPATIALHASH_H__
#define __NKENTSEU_NKPHYSICS_NKSPATIALHASH_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkSpatialHash.h — voisinage de particules en O(N) par HACHAGE SPATIAL
// (2026-09-05, pour l'auto-collision du tissu ; les cheveux en hériteront).
//
// Référence : Teschner, Heidelberger, Müller, Pomeranets, Gross, « Optimized
// Spatial Hashing for Collision Detection of Deformable Objects », VMV 2003 —
// cellule = floor(p / cellSize), clé = (x·73856093 xor y·19349663 xor
// z·83492791) mod H (les trois grands premiers de l'article, §3.2), H ~ 2N.
//
// Pourquoi pas la grille du SPH (NkSPHSolver::BuildNeighbors) : c'est le même
// tri par comptage, mais elle est une méthode PRIVÉE de NKRenderer soudée à
// `NkSPHParams` (boîte fixe boundsMin/Max, cellule = h) et à ses tampons de
// noyau (gradW, W) ; NKPhysics ne voit pas NKRenderer, et une nappe n'a pas de
// boîte fixe : son AABB change à chaque pas et peut couvrir 1 m x 1 m x 1 m
// avec des cellules de 3 mm (256² : 320³ = 32 M de cellules pour une grille
// dense — le hachage en garde 2N). Le tri par comptage est repris tel quel
// (même schéma que le SPH : compte par cellule, préfixe, dispersion) ; seule
// l'adresse de cellule est hachée. Le jour où le SPH veut une boîte mobile,
// c'est cette structure qu'il prend, pas l'inverse.
//
// Zéro STL, zéro allocation en régime établi (tampons réutilisés).
// =============================================================================
/**
 * @file NkSpatialHash.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Voisinage de points 3D en temps linéaire par hachage spatial (auto-collision du tissu).
 * @ingroup PhysicsModule
 */
#include "NKMath/NkVec.h"
#include "NKContainers/Sequential/NkVector.h"
// NkVec3f (alias physics::NkVec3f) : l'en-tête se lit seul, sans dépendre de qui l'inclut.
#include "NKPhysics/NkPhysicsTypes.h"

namespace nkentseu {
	namespace physics {

		/**
		 * @brief Table de voisinage de points 3D par hachage spatial (Teschner et al., 2003) : chaque point va dans une
		 *        cellule cubique, l'adresse de la cellule est hachée dans une table de taille puissance de deux, et les
		 *        indices sont triés par comptage. Les tampons sont réutilisés d'une construction à l'autre.
		 * @ingroup PhysicsModule
		 */
		class NkSpatialHash {
			public:
				// Construit la table pour `n` points de `X`, cellule `cellSize` (m).
				// Table de taille H = première puissance de deux >= 2n (>= 64).
				/**
				 * @brief Range les n points dans la table : cellule de côté cellSize (au moins 1e-6 m), table de H
				 *        cases, H étant la première puissance de deux au moins égale à 2n et à 64. Seuls les indices
				 *        sont gardés, pas les positions.
				 * @param X Positions des points (n éléments), lues pendant l'appel seulement.
				 * @param n Nombre de points.
				 * @param cellSize Côté d'une cellule, en mètres.
				 */
				void Build(const NkVec3f *X, uint32 n, float32 cellSize) {
					mCell = (cellSize > 1e-6f) ? cellSize : 1e-6f;
					mInv = 1.f / mCell;
					uint32 H = 64;
					while (H < 2u * n)
						H <<= 1;
					mMask = H - 1;
					mCount.Resize(H);
					mStart.Resize(H + 1);
					mSorted.Resize(n);
					mKey.Resize(n);
					uint32 *C = mCount.Data(), *S = mStart.Data(), *O = mSorted.Data(), *K = mKey.Data();
					for (uint32 c = 0; c < H; ++c)
						C[c] = 0;
					for (uint32 k = 0; k < n; ++k) {
						int32 cx, cy, cz;
						CellOf(X[k], cx, cy, cz);
						const uint32 h = Hash(cx, cy, cz);
						K[k] = h;
						++C[h];
					}
					S[0] = 0;
					for (uint32 c = 0; c < H; ++c)
						S[c + 1] = S[c] + C[c];
					for (uint32 c = 0; c < H; ++c)
						C[c] = 0;
					for (uint32 k = 0; k < n; ++k) {
						const uint32 h = K[k];
						O[S[h] + C[h]] = k;
						++C[h];
					}
					mN = n;
				}

				// Visite les candidats dans les 27 cellules autour de `p` : appelle
				// `fn(j)` pour chaque indice j rencontré (le filtrage par distance est
				// à la charge de l'appelant ; un hachage peut mêler deux cellules).
				/**
				 * @brief Appelle fn(j) pour chaque indice j rangé dans les 27 cellules autour de p. Le hachage peut
				 *        mêler des cellules : un indice peut venir d'une cellule éloignée, ou revenir deux fois. Le tri
				 *        par distance est à la charge de l'appelant.
				 * @param p Point dont on cherche les voisins.
				 * @param fn Fonction appelée avec l'indice (uint32) de chaque candidat.
				 */
				template <typename Fn> void Query(const NkVec3f &p, Fn &&fn) const {
					int32 cx, cy, cz;
					CellOf(p, cx, cy, cz);
					const uint32 *S = mStart.Data(), *O = mSorted.Data();
					for (int32 dz = -1; dz <= 1; ++dz)
						for (int32 dy = -1; dy <= 1; ++dy)
							for (int32 dx = -1; dx <= 1; ++dx) {
								const uint32 h = Hash(cx + dx, cy + dy, cz + dz);
								for (uint32 q = S[h]; q < S[h + 1]; ++q)
									fn(O[q]);
							}
				}

				/**
				 * @brief Nombre de points rangés par le dernier Build.
				 * @return Ce nombre (0 avant le premier Build).
				 */
				uint32 Count() const noexcept {
					return mN;
				}

				/**
				 * @brief Côté d'une cellule utilisé par le dernier Build.
				 * @return Ce côté, en mètres (0,01 avant le premier Build).
				 */
				float32 CellSize() const noexcept {
					return mCell;
				}

			private:
				void CellOf(const NkVec3f &p, int32 &cx, int32 &cy, int32 &cz) const noexcept {
					// floor, pas troncature : les coordonnées négatives comptent
					const float32 fx = p.x * mInv, fy = p.y * mInv, fz = p.z * mInv;
					cx = (int32)fx - (fx < 0.f && (float32)(int32)fx != fx ? 1 : 0);
					cy = (int32)fy - (fy < 0.f && (float32)(int32)fy != fy ? 1 : 0);
					cz = (int32)fz - (fz < 0.f && (float32)(int32)fz != fz ? 1 : 0);
				}

				uint32 Hash(int32 x, int32 y, int32 z) const noexcept {
					const uint32 h = ((uint32)x * 73856093u) ^ ((uint32)y * 19349663u) ^ ((uint32)z * 83492791u);
					return h & mMask;
				}

				NkVector<uint32> mCount, mStart, mSorted, mKey;
				float32 mCell = 0.01f, mInv = 100.f;
				uint32 mMask = 63, mN = 0;
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKSPATIALHASH_H__
