// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/createur/NKCsCreateur/NkCsMaillage.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE CORPS VU PAR LE CREATEUR : UN MAILLAGE, SES NORMALES, UNE GRILLE DE TRIANGLES (24/12/2026)
// =============================================================================
//  Le createur de cheveux (NkCsMeches.h) et ses suivants (pilosite, vetements) ont besoin du corps sous trois formes :
//    1. ses sommets et ses triangles (un .obj du studio : metres, Y en haut, face vers +Z ; les polygones sont coupes en
//       eventail) ;
//    2. ses normales par sommet (moyenne des normales des faces, ponderee par l'aire) ;
//    3. une GRILLE uniforme de triangles, pour trouver le point de la peau le plus proche d'un point de l'espace et dire
//       s'il est dehors ou dedans (le signe du produit scalaire avec la normale interpolee au point trouve).
//  Le point le plus proche sur un triangle : la methode par regions de Voronoi (Ericson, « Real-Time Collision
//  Detection », 2005, § 5.1.5), ecrite ici.
// -----------------------------------------------------------------------------
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace studio {

		/// Un vecteur a trois composantes, a nous (le createur n'a besoin que de ces operations).
		struct NkCsV3 {
			float32 x = 0.f, y = 0.f, z = 0.f;
			NkCsV3() = default;
			NkCsV3(float32 a, float32 b, float32 c) : x(a), y(b), z(c) {}
			NkCsV3 operator+(const NkCsV3 &o) const { return NkCsV3(x + o.x, y + o.y, z + o.z); }
			NkCsV3 operator-(const NkCsV3 &o) const { return NkCsV3(x - o.x, y - o.y, z - o.z); }
			NkCsV3 operator*(float32 s) const { return NkCsV3(x * s, y * s, z * s); }
			NkCsV3 &operator+=(const NkCsV3 &o) {
				x += o.x;
				y += o.y;
				z += o.z;
				return *this;
			}
		};
		inline float32 NkCsDot(const NkCsV3 &a, const NkCsV3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
		inline NkCsV3 NkCsCross(const NkCsV3 &a, const NkCsV3 &b) {
			return NkCsV3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
		}
		inline float32 NkCsLong(const NkCsV3 &a) { return math::NkSqrt(NkCsDot(a, a)); }
		/// Le vecteur norme ; `secours` s'il est presque nul.
		inline NkCsV3 NkCsNorme(const NkCsV3 &a, const NkCsV3 &secours = NkCsV3(0.f, 1.f, 0.f)) {
			const float32 l = NkCsLong(a);
			return l > 1e-12f ? a * (1.f / l) : secours;
		}

		/// Le resultat d'une recherche du point le plus proche.
		struct NkCsProche {
			bool trouve = false;	///< faux : aucun triangle a moins du rayon demande
			NkCsV3 point;			///< le point de la peau le plus proche
			NkCsV3 normale;			///< la normale interpolee en ce point (normee)
			float32 distance = 0.f; ///< la distance non signee
			float32 signe = 1.f;	///< +1 dehors, -1 dedans (par la normale interpolee)
			uint32 triangle = 0u;
		};

		/// Le corps : sommets, triangles, normales, grille.
		struct NkCsMaillage {
			NkVector<NkCsV3> p;		 ///< positions (metres)
			NkVector<NkCsV3> n;		 ///< normales par sommet (normees)
			NkVector<uint32> tri;	 ///< 3 indices par triangle
			NkCsV3 bmin, bmax;		 ///< la boite des sommets

			/// Lit un .obj (v et f ; uv et normales ignorees ; polygones en eventail). Faux si illisible ou vide.
			bool Charger(const char *chemin);
			/// La boite et les normales, une fois `p` et `tri` remplis (Charger l'appelle ; la fenetre du studio aussi,
			/// avec le corps qu'elle vient de construire).
			void Finaliser();
			/// Les normales par sommet (aire ponderee).
			void Normales();
			/// La grille des triangles dont un sommet est au-dessus de `yMin`, cellule `cellule` (metres).
			void Grille(float32 cellule, float32 yMin);
			/// Le point de la peau le plus proche de `q` a moins de `rayon` (triangles de la grille seulement).
			NkCsProche PlusProche(const NkCsV3 &q, float32 rayon) const;
			/// L'aire d'un triangle.
			float32 Aire(uint32 t) const;

			// la grille (tableaux compacts : debut de chaque cellule dans `cellTri`)
			NkCsV3 gmin;
			float32 gcell = 0.f;
			int32 gnx = 0, gny = 0, gnz = 0;
			NkVector<uint32> cellDebut;
			NkVector<uint32> cellTri;
			mutable NkVector<uint32> tampon; ///< le tampon de la derniere requete (un triangle vu une fois)
			mutable uint32 requete = 0u;
		};

		/// Le point du triangle (a, b, c) le plus proche de q, et ses coordonnees barycentriques (u, v, w).
		NkCsV3 NkCsPointTriangle(const NkCsV3 &q, const NkCsV3 &a, const NkCsV3 &b, const NkCsV3 &c, float32 &u,
								 float32 &v, float32 &w);

	} // namespace studio
} // namespace nkentseu
