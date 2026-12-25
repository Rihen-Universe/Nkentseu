// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
/**
 * @file NkMeshNettoyage.h
 * @brief Le nettoyage d'un nuage de points ou d'un maillage bruité (reconstruction, générateurs, scans) : points
 *        isolés, lissage et autres opérations.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    NkMeshNettoyage.h
// @Brief   NETTOYER un nuage de points ou un maillage bruite (reconstruction
//          video/photo, sorties de generateurs, scans) : points isoles, lissage
//          qui garde les aretes, projection sur une surface lisse.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// POURQUOI CE MODULE (Rodolf, 18/11/2026 : « tout de suite ou des que possible »)
//   Une sortie de reconstruction arrive avec du bruit et des points perdus. La
//   comparer a NKAvatar ou la retopologier sans la nettoyer, c'est mesurer le
//   bruit. Trois operations NON nodales (le nodal viendra par-dessus) :
//     1. NkPointsIsoles     : Statistical Outlier Removal ;
//     2. NkLisserAretes     : filtrage bilateral des normales + sommets ;
//     3. NkProjeterMLS      : Moving Least Squares, plan ou polynome local.
//
// DEUX ETAGES
//   - TABLEAUX : positions (+ faces en CSR pour le lissage). Aucun maillage
//     d'edition : c'est ce que le banc, un nuage de points ou un autre module
//     appelle.
//   - ENVELOPPES NkEdit* : agissent sur la SELECTION d'un NkEditMesh, sur
//     l'IDENTITE SOUDEE (BuildVertexMerge). Sans soudure, les 3 copies d'un coin
//     de cube partiraient chacune de leur cote. C'est ce que la commande
//     d'edition appelle (annulable, rejouable).
//
// L'ALGORITHME EST A NOUS. Open3D (MIT) pourrait servir de JUGE exterieur, dans
// un outil a part, jamais ici. CPU pur, aucun std::, grille spatiale O(N).
// -----------------------------------------------------------------------------

#include "NKRenderer/Mesh/NkEditMesh.h"
#include "NKRenderer/Mesh/NkMeshNettoyageParams.h"

namespace nkentseu {
	namespace renderer {

		// moyenne / ecartType / seuil : ceux de la DERNIERE passe effectuee.
		struct NkIsolesRapport {
				uint32 points = 0;		 ///< points traites
				uint32 aberrants = 0;	 ///< points marques
				float32 moyenne = 0.f;	 ///< moyenne des distances moyennes aux k voisins
				float32 ecartType = 0.f; ///< ecart-type de ces distances (n - 1)
				float32 seuil = 0.f;	 ///< moyenne + n x ecart-type
				uint32 ilots = 0;		 ///< (maillage) composantes detachees retirees
				uint32 maillage = 0;	 ///< 1 : la selection designait un maillage (ilots), 0 : un nuage (SOR)
		};

		// `aberrant` recoit n octets (1 = aberrant). Rend le nombre de points marques.
		// `distMoy`, si fourni, recoit la distance moyenne aux k voisins de chaque
		// point (pour un juge exterieur).
		uint32 NkPointsIsoles(const NkVec3f *p, uint32 n, const NkIsolesParams &prm, uint8 *aberrant,
							  NkIsolesRapport *rapport = nullptr, float32 *distMoy = nullptr) noexcept;

		struct NkLissageRapport {
				uint32 faces = 0, sommets = 0, sommetsMobiles = 0;
				float32 sigmaCentres = 0.f; ///< Wc effectif (unites monde)
				float32 deplacementMoyen = 0.f;
		};

		// Lisse en gardant les aretes. `pos` : nv positions SOUDEES, modifiees sur place.
		// Faces en CSR : face f = faceVerts[faceStart[f] .. faceStart[f+1]] (nf + 1 entrees).
		// `mobile` (nv octets) : 1 = le sommet peut bouger ; nullptr = tous.
		bool NkLisserAretes(NkVec3f *pos, uint32 nv, const uint32 *faceStart, uint32 nf, const uint32 *faceVerts,
							const uint8 *mobile, const NkLissageAretesParams &prm,
							NkLissageRapport *rapport = nullptr) noexcept;

		struct NkMLSRapport {
				uint32 points = 0, projetes = 0, tropPeuDeVoisins = 0;
				float32 espacement = 0.f, rayon = 0.f;
				float32 deplacementMoyen = 0.f;
		};

		// Projette les points `mobile` (nullptr = tous) sur la surface MLS du nuage
		// `src` (n points). Toutes les projections sont calculees sur le nuage
		// D'ENTREE, puis ecrites (pas de dependance a l'ordre). `out` peut etre `src`.
		bool NkProjeterMLS(const NkVec3f *src, uint32 n, const uint8 *mobile, const NkProjectionMLSParams &prm,
						   NkVec3f *out, NkMLSRapport *rapport = nullptr) noexcept;

		// ── ENVELOPPES SUR LE MAILLAGE D'EDITION (selection, identite soudee) ──
		// Rendent true si la geometrie a change. Rien de selectionne : rien ne
		// change (comme Mesh > Clean Up de Blender).
		// NkEditNettoyerIsoles CHOISIT selon la selection (Rodolf, 19/11) : au moins une
		// face entierement choisie -> MAILLAGE : seuls les ILOTS partent (composantes <=
		// ilotRelatif x la plus grande), la surface n'est jamais trouee ; sinon -> NUAGE :
		// SOR sur les sommets choisis.
		bool NkEditNettoyerIsoles(NkEditMesh &m, const NkIsolesParams &prm, NkIsolesRapport *r = nullptr);
		bool NkEditLisserAretes(NkEditMesh &m, const NkLissageAretesParams &prm, NkLissageRapport *r = nullptr);
		bool NkEditProjeterMLS(NkEditMesh &m, const NkProjectionMLSParams &prm, NkMLSRapport *r = nullptr);

	} // namespace renderer
} // namespace nkentseu
