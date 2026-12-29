#pragma once

#ifndef __NKENTSEU_NKVFX_NKWATERMESHBUILDER_H__
#define __NKENTSEU_NKVFX_NKWATERMESHBUILDER_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.

/**
 * @file NkWaterMeshBuilder.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le producteur d'eau : d'une caméra à des sommets et des indices, sans connaître aucun hôte.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkvfx-eau.md
 * @ingroup NKVFX
 */

#include "NKMath/NkProjectedGrid.h"
#include "NKMath/NkWaterSurface.h"
#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace vfx {

		/**
		 * @struct NkWaterMeshParams
		 * @brief Les paramètres d'un appel du producteur d'eau : grille, houle, perturbation, temps et couleur.
		 * @note Chaque défaut rend le résultat d'avant au bit (pas de perturbation, couleur constante). Le fond est
		 * plat, faute de terrain : ce que cela rend faux est dans la page du manuel.
		 */
		struct NkWaterMeshParams {
				math::NkProjectedGridParams grid; ///< la grille projetée (taille, plan de repos `baseY`)
				math::NkWaterParams waves;		  ///< la houle, évaluée par NkWaterEval
				/** @brief La perturbation par les corps (creux d'une carène, trace) : EMPRUNTÉE, la même que la
				 * physique interroge ; nulle (défaut) : NkWaterEval ne touche à rien, au bit. */
				const math::NkWaterDisturbance *disturbance = nullptr;
				float32 time = 0.f;			///< le temps de la houle
				uint32 color = 0xFFFFFFFFu; ///< RGBA8 empaqueté, constant, donné à chaque sommet quand `shade` est faux

				bool shade = false; ///< vrai : couleur par sommet (Beer-Lambert puis écume) ; faux (défaut) : `color`
				math::NkWaterOptics optics; ///< l'optique de l'eau, lue par NkWaterShade et NkWaterFoam

				float32 bottomDepth = 3.f; ///< profondeur du fond PLAT sous le plan de repos (aucun terrain ici)
				math::NkVec3f bottomColor = {0.45f, 0.40f, 0.30f}; ///< albédo du fond (sable clair)
				math::NkVec3f foamColor = {0.92f, 0.95f, 0.97f};   ///< la couleur vers laquelle l'écume blanchit
		};

		/**
		 * @fn NkWaterPackColor
		 * @brief Empaquette une couleur pour NkVertexLayout::Default3D : l'octet de poids faible est le ROUGE.
		 * @param c La couleur linéaire, bornée à [0, 1] par canal.
		 * @param a L'alpha, borné à [0, 1].
		 * @return La couleur RGBA8 empaquetée (alpha en poids fort), pas 0xRRGGBBAA.
		 * @note La forme est celle de PackRGBA (NkMeshSystem.cpp), la source de vérité de ce format.
		 */
		NK_FORCE_INLINE uint32 NkWaterPackColor(const math::NkVec3f &c, float32 a = 1.f) noexcept {
			const float32 r = math::NkClamp(c.x, 0.f, 1.f);
			const float32 g = math::NkClamp(c.y, 0.f, 1.f);
			const float32 b = math::NkClamp(c.z, 0.f, 1.f);
			const float32 al = math::NkClamp(a, 0.f, 1.f);
			return ((uint32)(al * 255.f + 0.5f) << 24) | ((uint32)(b * 255.f + 0.5f) << 16) |
				   ((uint32)(g * 255.f + 0.5f) << 8) | (uint32)(r * 255.f + 0.5f);
		}

		/**
		 * @fn NkWaterSurfaceColor
		 * @brief La couleur d'un point de surface : Beer-Lambert sur le fond plat, PUIS l'écume qui blanchit.
		 * @param p Les paramètres (optique, fond, couleur de l'écume, plan de repos).
		 * @param waveY La hauteur de vague autour de zéro, telle que la rend NkWaterEval.
		 * @param jacobianXZ Le jacobien horizontal du point.
		 * @param foamOut Reçoit la valeur d'écume (0 à 1), s'il est fourni.
		 * @return La couleur linéaire du point.
		 * @note Exposée pour qu'un instrument refasse le calcul et le compare à ce qui est peint.
		 */
		NK_FORCE_INLINE math::NkVec3f NkWaterSurfaceColor(const NkWaterMeshParams &p, float32 waveY, float32 jacobianXZ,
														  float32 *foamOut = nullptr) noexcept {
			// `NkWaterEval` rend une hauteur AUTOUR DE ZÉRO ; la surface absolue est
			// `baseY + waveY`, et le fond plat est `baseY - bottomDepth`. La
			// soustraction passe par `NkWaterDepth` et non par une expression écrite
			// ici : une seconde copie divergerait un jour.
			const float32 depth = math::NkWaterDepth(p.grid.baseY + waveY, p.grid.baseY - p.bottomDepth);
			const math::NkVec3f water = math::NkWaterShade(p.optics, p.bottomColor, depth);
			// `NkWaterFoam` prend la hauteur AUTOUR DE ZÉRO : `crestHeight` est une
			// hauteur de crête au-dessus du repos, pas une altitude absolue.
			const float32 f = math::NkWaterFoam(p.optics, depth, waveY, jacobianXZ);
			if (foamOut != nullptr)
				*foamOut = f;
			return water + (p.foamColor - water) * f;
		}

		/**
		 * @fn NkWaterVertexCount
		 * @brief Le nombre de sommets écrits, depuis la grille seule : (cols + 1) x (rows + 1).
		 * @param g La grille.
		 * @return Le nombre de sommets.
		 * @note Tu dimensionnes tes tampons AVANT l'appel, sans périphérique ni caméra.
		 */
		NK_FORCE_INLINE uint32 NkWaterVertexCount(const math::NkProjectedGridParams &g) noexcept {
			return (g.cols + 1u) * (g.rows + 1u);
		}

		/**
		 * @fn NkWaterIndexCount
		 * @brief Le nombre d'indices du pavage, depuis la grille seule.
		 * @param g La grille.
		 * @return math::NkProjectedGridIndexCount(g.cols, g.rows).
		 */
		NK_FORCE_INLINE uint32 NkWaterIndexCount(const math::NkProjectedGridParams &g) noexcept {
			return math::NkProjectedGridIndexCount(g.cols, g.rows);
		}

		/**
		 * @fn NkWaterBuildIndices
		 * @brief Écrit les indices du pavage de la grille (délégué à NKMath, sans copie).
		 * @param g La grille.
		 * @param out Reçoit les indices.
		 * @param capacity La capacité de `out`.
		 * @return Ce que rend math::NkProjectedGridIndices pour `g.cols` x `g.rows`.
		 */
		NK_FORCE_INLINE uint32 NkWaterBuildIndices(const math::NkProjectedGridParams &g, uint32 *out,
												   uint32 capacity) noexcept {
			return math::NkProjectedGridIndices(g.cols, g.rows, out, capacity);
		}

		/**
		 * @fn NkWaterBuildVertices
		 * @brief Remplit les sommets de la surface d'eau de cette image, déplacés par la houle et la perturbation.
		 * @param proj La projection de la caméra.
		 * @param view La vue de la caméra.
		 * @param eye La position de l'œil.
		 * @param p Les paramètres (grille, houle, perturbation, temps, couleur).
		 * @param out Reçoit les sommets ; au moins NkWaterVertexCount(p.grid).
		 * @param capacity La capacité de `out`.
		 * @param missing Reçoit le nombre de sommets manquants, s'il est fourni : il distingue « rien à dessiner » de
		 *        « la grille a des trous ».
		 * @param jacobianOut Reçoit le jacobien horizontal de chaque sommet (même capacité que `out`), s'il est fourni.
		 * @return Le nombre de sommets écrits, ou zéro en cas de refus : `out` nul ou trop petit, grille vide, eau hors
		 * du champ, ou au moins un sommet dont le rayon rate le plan (jamais un maillage à trous).
		 */
		uint32 NkWaterBuildVertices(const math::NkMat4f &proj, const math::NkMat4f &view, const math::NkVec3f &eye,
									const NkWaterMeshParams &p, renderer::NkVertex3D *out, uint32 capacity,
									uint32 *missing = nullptr, float32 *jacobianOut = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFX_NKWATERMESHBUILDER_H__
