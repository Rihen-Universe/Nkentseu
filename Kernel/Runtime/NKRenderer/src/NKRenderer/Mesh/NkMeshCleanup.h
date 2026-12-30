/**
 * @file NkMeshCleanup.h
 * @brief Le nettoyage d'un nuage de points ou d'un maillage bruité (reconstruction, générateurs, scans) : points
 *        isolés, lissage et autres opérations.
 * @details NETTOYER un nuage de points ou un maillage bruite (reconstruction
 *                   video/photo, sorties de generateurs, scans) : points isoles, lissage
 *                   qui garde les aretes, projection sur une surface lisse.
 *
 *          POURQUOI CE MODULE (Rodolf, 18/11/2026 : « tout de suite ou des que possible »)
 *            Une sortie de reconstruction arrive avec du bruit et des points perdus. La
 *            comparer a NKAvatar ou la retopologier sans la nettoyer, c'est mesurer le
 *            bruit. Trois operations NON nodales (le nodal viendra par-dessus) :
 *              1. NkPointsIsoles     : Statistical Outlier Removal ;
 *              2. NkLisserAretes     : filtrage bilateral des normales + sommets ;
 *              3. NkProjeterMLS      : Moving Least Squares, plan ou polynome local.
 *
 *          DEUX ETAGES
 *            - TABLEAUX : positions (+ faces en CSR pour le lissage). Aucun maillage
 *              d'edition : c'est ce que le banc, un nuage de points ou un autre module
 *              appelle.
 *            - ENVELOPPES NkEdit* : agissent sur la SELECTION d'un NkEditMesh, sur
 *              l'IDENTITE SOUDEE (BuildVertexMerge). Sans soudure, les 3 copies d'un coin
 *              de cube partiraient chacune de leur cote. C'est ce que la commande
 *              d'edition appelle (annulable, rejouable).
 *
 *          L'ALGORITHME EST A NOUS. Open3D (MIT) pourrait servir de JUGE exterieur, dans
 *          un outil a part, jamais ici. CPU pur, aucun std::, grille spatiale O(N).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMESHCLEANUP_H__
#define __NKENTSEU_NKRENDERER_NKMESHCLEANUP_H__

#include "NKRenderer/Mesh/NkEditMesh.h"
#include "NKRenderer/Mesh/NkMeshCleanupParams.h"

namespace nkentseu {
	namespace renderer {

		/// @brief moyenne / standardDeviation / seuil : ceux de la DERNIERE passe effectuee.
		struct NkIsolatedReport {
				uint32 points = 0;				 ///< points traites
				uint32 aberrants = 0;			 ///< points marques
				float32 mean = 0.f;				 ///< moyenne des distances moyennes aux k voisins
				float32 standardDeviation = 0.f; ///< ecart-type de ces distances (n - 1)
				float32 threshold = 0.f;		 ///< moyenne + n x ecart-type
				uint32 ilots = 0;				 ///< (maillage) composantes detachees retirees
				uint32 mesh = 0;			 ///< 1 : la selection designait un maillage (ilots), 0 : un nuage (SOR)
		};

		/// @brief `aberrant` recoit n octets (1 = aberrant). Rend le nombre de points marques.
		/// `distMoy`, si fourni, recoit la distance moyenne aux k voisins de chaque
		/// point (pour un juge exterieur).
		uint32 NkPointsIsoles(const NkVec3f *p, uint32 n, const NkIsolatedParams &prm, uint8 *aberrant,
							  NkIsolatedReport *rapport = nullptr, float32 *distMoy = nullptr) noexcept;

		/// @brief Le compte rendu d'un lissage d'arêtes.
		struct NkSmoothingReport {
				uint32 faces = 0, vertices = 0, movingVertices = 0; ///< Faces, sommets et sommets déplacés.
				float32 sigmaCentres = 0.f; ///< Wc effectif (unites monde)
				float32 meanDisplacement = 0.f; ///< Déplacement moyen.
		};

		/// @brief Lisse en gardant les aretes. `pos` : nv positions SOUDEES, modifiees sur place.
		/// Faces en CSR : face f = faceVerts[faceStart[f] .. faceStart[f+1]] (nf + 1 entrees).
		/// `mobile` (nv octets) : 1 = le sommet peut bouger ; nullptr = tous.
		bool NkLisserAretes(NkVec3f *pos, uint32 nv, const uint32 *faceStart, uint32 nf, const uint32 *faceVerts,
							const uint8 *mobile, const NkEdgeSmoothingParams &prm,
							NkSmoothingReport *rapport = nullptr) noexcept;

		/// @brief Le compte rendu d'une projection par moindres carrés glissants.
		struct NkMLSReport {
				/// @brief Points traités, projetés et ignorés faute de voisins.
				uint32 points = 0, projetes = 0, tooFewNeighbors = 0;
				float32 espacement = 0.f, radius = 0.f; ///< Espacement des points et rayon de recherche.
				float32 meanDisplacement = 0.f; ///< Déplacement moyen.
		};

		/// @brief Projette les points `mobile` (nullptr = tous) sur la surface MLS du nuage
		/// `src` (n points). Toutes les projections sont calculees sur le nuage
		/// D'ENTREE, puis ecrites (pas de dependance a l'ordre). `out` peut etre `src`.
		bool NkProjeterMLS(const NkVec3f *src, uint32 n, const uint8 *mobile, const NkProjectionMLSParams &prm,
						   NkVec3f *out, NkMLSReport *rapport = nullptr) noexcept;

		/// @brief ── ENVELOPPES SUR LE MAILLAGE D'EDITION (selection, identite soudee) ──
		/// Rendent true si la geometrie a change. Rien de selectionne : rien ne
		/// change (comme Mesh > Clean Up de Blender).
		/// NkEditCleanIsolated CHOISIT selon la selection (Rodolf, 19/11) : au moins une
		/// face entierement choisie -> MAILLAGE : seuls les ILOTS partent (composantes <=
		/// ilotRelatif x la plus grande), la surface n'est jamais trouee ; sinon -> NUAGE :
		/// SOR sur les sommets choisis.
		bool NkEditCleanIsolated(NkEditMesh &m, const NkIsolatedParams &prm, NkIsolatedReport *r = nullptr);
		/// @brief Lisse les arêtes d'un maillage.
		/// @param m Le maillage, modifié sur place.
		/// @param prm Les réglages.
		/// @param r Compte rendu facultatif.
		/// @return Faux si l'opération n'a pas pu se faire.
		bool NkEditLisserAretes(NkEditMesh &m, const NkEdgeSmoothingParams &prm, NkSmoothingReport *r = nullptr);
		/// @brief Projette les sommets sur une surface lissée par moindres carrés glissants.
		/// @param m Le maillage, modifié sur place.
		/// @param prm Les réglages.
		/// @param r Compte rendu facultatif.
		/// @return Faux si l'opération n'a pas pu se faire.
		bool NkEditProjeterMLS(NkEditMesh &m, const NkProjectionMLSParams &prm, NkMLSReport *r = nullptr);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMESHCLEANUP_H__
