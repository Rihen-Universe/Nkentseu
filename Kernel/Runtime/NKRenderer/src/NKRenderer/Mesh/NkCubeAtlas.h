// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKCUBEATLAS_H__
#define __NKENTSEU_NKRENDERER_NKCUBEATLAS_H__
// =============================================================================
// NkCubeAtlas.h  — NKRenderer (Mesh/)
// =============================================================================
// LE CUBE PRIMITIF, UNE SEULE SOURCE, ET SON DEPLIAGE (25/12/2026).
//
// NkBuildCubeData construit les 24 sommets et 36 indices du cube de NkMeshSystem::GetCube() ;
// BuildPrimitives l'appelle, et la peinture de Nogee aussi (la geometrie cote processeur ne vit
// qu'ici). `uv` ne change pas : chaque face couvre [0,1], ce que les materiaux qui se repetent
// attendent (PV3DE, Tutoriels3D, Sandbox...). `uv2` recoit le DEPLIAGE : un atlas 3 x 2, une case
// par face, avec une marge d'un texel (a NK_CUBE_ATLAS_TEXELS) entre les cases contre les bavures.
// C'est le canal d'un depliage unique : la carte de lumiere du PBR (NkCarteLumiereLire) le lit, la
// carte peinte le lira.
//
// Convention de l'atlas : face f en colonne f % 3, ligne f / 3 ; u vers la droite, v vers le bas.
// Ordre des faces (celui des sous-maillages du cube) : 0 = +Z, 1 = -Z, 2 = -X, 3 = +X, 4 = +Y, 5 = -Y.
//
// Contre-epreuves du banc (m13) de Nogee, par NK_CUBE_MUTATION :
//   « uv-partages » : uv2 recoit les UV de la face, partagees par les six (l'ancien partage) ;
//   « uv-modifie »  : uv change (u retourne), ce que le banc doit voir ;
//   « uv2-ancien »  : uv2 = {0, 0} comme avant, pour comparer l'image du cube avant et apres le depliage.
// =============================================================================
#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {

		static constexpr uint32 NK_CUBE_FACES = 6;			///< faces du cube
		static constexpr uint32 NK_CUBE_ATLAS_COLONNES = 3; ///< colonnes de l'atlas de uv2
		static constexpr uint32 NK_CUBE_ATLAS_ROWS = 2;		///< lignes de l'atlas de uv2
		/// La resolution de reference de l'atlas : la marge entre deux cases y vaut un texel.
		static constexpr uint32 NK_CUBE_ATLAS_TEXELS = 1024;

		/**
		 * @brief La case d'une face dans l'atlas de uv2, marge comprise (la case utile).
		 * @param face  La face, de 0 a 5 (au-dela : la face 5).
		 * @param umin  Recoit le bord gauche.
		 * @param vmin  Recoit le bord haut.
		 * @param umax  Recoit le bord droit.
		 * @param vmax  Recoit le bord bas.
		 */
		void NkCubeAtlasCase(uint32 face, float32 &umin, float32 &vmin, float32 &umax, float32 &vmax) noexcept;

		/**
		 * @brief Les UV d'un point de la face, ramenees dans la case de cette face.
		 * @param face   La face, de 0 a 5.
		 * @param uvFace Les UV du point sur sa face, dans [0,1].
		 * @return Les UV dans l'atlas (uv2).
		 */
		NkVec2f NkCubeAtlasUV(uint32 face, const NkVec2f &uvFace) noexcept;

		/**
		 * @brief Les sommets et les indices du cube unite centre de GetCube() : 6 faces de 4 sommets, deux
		 *        triangles par face, normales, tangentes, `uv` par face et `uv2` deplie.
		 * @param sommets Recoit 24 sommets (le contenu d'avant est remplace).
		 * @param indices Recoit 36 indices (le contenu d'avant est remplace).
		 */
		void NkBuildCubeData(NkVector<NkVertex3D> &sommets, NkVector<uint32> &indices) noexcept;

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKCUBEATLAS_H__
