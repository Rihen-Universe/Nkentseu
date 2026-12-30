// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKGIZMO3DTYPES_H__
#define __NKENTSEU_NKRHI_NKGIZMO3DTYPES_H__
/**
 * @file NkGizmo3DTypes.h
 * @brief Les types du gizmo 3D de manipulation : espace, mode, axes, résultat d'une manipulation et réglages.
 * @note Le gizmo lui-même (NkGizmo3D.h) n'est pas écrit ; aucun fichier n'inclut celui-ci.
 * @ingroup RHIModule
 */

#include "NKMath/NKMath.h"
#include "NKMath/NkColor.h"

namespace nkentseu {

	// Espace de manipulation
	/**
	 * @enum NkGizmoSpace
	 * @brief L'espace des axes du gizmo : local à l'objet, du monde, d'Euler (rotation seule) ou normal à la
	 *        face (déplacement).
	 */
	enum class NkGizmoSpace : uint8 {
		NK_GizmoSpace_Local,  ///< axes locaux de l'objet
		NK_GizmoSpace_World,  ///< axes mondiaux
		NK_GizmoSpace_Gimbal, ///< axes d'Euler (rotation uniquement)
		NK_GizmoSpace_Normal  ///< perpendiculaire à la face (pour translate)
	};

	// Mode de transformation
	/**
	 * @enum NkGizmoMode
	 * @brief La transformation que fait le gizmo : déplacer, tourner ou mettre à l'échelle.
	 */
	enum class NkGizmoMode : uint8 { NK_GizmoMode_Translate, NK_GizmoMode_Rotate, NK_GizmoMode_Scale };

	// Axe ou combinaison d'axes
	/**
	 * @enum NkGizmoAxis
	 * @brief Un axe ou une combinaison d'axes, en drapeaux (X = 1, Y = 2, Z = 4).
	 */
	enum class NkGizmoAxis : uint8 {
		NK_GizmoAxis_None = 0, ///< aucun axe
		NK_GizmoAxis_X = 1 << 0, ///< l'axe X
		NK_GizmoAxis_Y = 1 << 1, ///< l'axe Y
		NK_GizmoAxis_Z = 1 << 2, ///< l'axe Z
		NK_GizmoAxis_XY = NK_GizmoAxis_X | NK_GizmoAxis_Y, ///< le plan XY
		NK_GizmoAxis_XZ = NK_GizmoAxis_X | NK_GizmoAxis_Z, ///< le plan XZ
		NK_GizmoAxis_YZ = NK_GizmoAxis_Y | NK_GizmoAxis_Z, ///< le plan YZ
		NK_GizmoAxis_XYZ = NK_GizmoAxis_X | NK_GizmoAxis_Y | NK_GizmoAxis_Z ///< les trois axes ensemble
	};

	/**
	 * @fn operator|
	 * @brief Réunit deux jeux d'axes.
	 * @param a Le premier jeu.
	 * @param b Le second jeu.
	 * @return Les axes de a et de b.
	 */
	inline NkGizmoAxis operator|(NkGizmoAxis a, NkGizmoAxis b) {
		return (NkGizmoAxis)((uint8)a | (uint8)b);
	}

	/**
	 * @fn HasFlag
	 * @brief Dit si un jeu d'axes en partage au moins un avec un autre.
	 * @param a Le jeu testé.
	 * @param f Les axes cherchés.
	 * @return Vrai si au moins un axe de f est dans a (pas tous).
	 */
	inline bool HasFlag(NkGizmoAxis a, NkGizmoAxis f) {
		return ((uint8)a & (uint8)f) != 0;
	}

	// Résultat d'une manipulation
	/**
	 * @struct NkGizmo3DResult
	 * @brief Ce qu'une manipulation a changé : écarts de position, de rotation (degrés, Euler) et d'échelle, et
	 *        l'axe saisi.
	 */
	struct NkGizmo3DResult {
			bool changed = false; ///< vrai si la manipulation a changé quelque chose cette image
			math::NkVec3 deltaPosition = {0, 0, 0}; ///< déplacement de cette image
			math::NkVec3 deltaRotation = {0, 0, 0}; ///< degrés (Euler)
			math::NkVec3 deltaScale = {0, 0, 0}; ///< changement d'échelle de cette image
			NkGizmoAxis activeAxis = NkGizmoAxis::NK_GizmoAxis_None; ///< axe ou plan saisi
	};

	// Configuration
	/**
	 * @struct NkGizmo3DConfig
	 * @brief Les réglages du gizmo : mode, espace, axes visibles, tailles en unités du monde, aimantation
	 *        (pas de déplacement, d'angle en degrés, d'échelle) et couleurs (RGBA de 0 à 255).
	 */
	struct NkGizmo3DConfig {
			NkGizmoMode mode = NkGizmoMode::NK_GizmoMode_Translate; ///< mode : déplacement, rotation ou échelle
			NkGizmoSpace space = NkGizmoSpace::NK_GizmoSpace_World; ///< repère : monde ou local
			NkGizmoAxis visibleAxes = NkGizmoAxis::NK_GizmoAxis_XYZ; ///< axes affichés
			float axisLength = 1.2f; ///< longueur d'un axe
			float arrowHeadSize = 0.1f; ///< taille de la pointe d'une flèche
			float lineWidth = 3.0f; ///< épaisseur des lignes
			float planeOpacity = 0.25f; ///< opacité des plans
			float rotationCircleRadius = 1.1f; ///< rayon des cercles de rotation
			float scaleHandleOffset = 1.1f; ///< distance des poignées d'échelle
			bool showCenter = true; ///< vrai : dessine la poignée du centre
			bool showAxisLabels = true; ///< vrai : dessine le nom des axes
			bool snapEnabled = false; ///< vrai : l'aimantation est active
			float snapTranslate = 0.25f; ///< pas de l'aimantation du déplacement
			float snapRotate = 15.0f; ///< degrés
			float snapScale = 0.1f; ///< pas de l'aimantation de l'échelle

			/// @brief Couleurs
			math::NkColor colorX = {230, 80, 80, 255};
			math::NkColor colorY = {80, 230, 80, 255}; ///< couleur de l'axe Y
			math::NkColor colorZ = {80, 80, 230, 255}; ///< couleur de l'axe Z
			math::NkColor colorSelected = {255, 200, 0, 255}; ///< couleur de l'élément saisi
			math::NkColor colorPlane = {128, 128, 128, 64}; ///< couleur des plans
			math::NkColor colorCenter = {200, 200, 200, 255}; ///< couleur du centre
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKGIZMO3DTYPES_H__
