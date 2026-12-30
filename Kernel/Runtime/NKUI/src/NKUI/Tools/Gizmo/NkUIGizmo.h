/**
 * @file NkUIGizmo.h
 * @brief Gizmo de transformation (déplacement, rotation, échelle) en 2D et en 3D, et grille de sol, dessinés avec la
 *        liste de dessin de NKUI.
 * @ingroup NKUI
 * @note La longueur des axes (NkUIGizmoConfig::axisLength) est fixe en pixels ; le sol plein se règle par
 *       NkUIGridConfig::solid. Détail et ancien journal des corrections :
 *       Docs/site/fr/nkentseu/manuel/runtime/nkui-viewport-3d.md.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIGIZMO_H__
#define __NKENTSEU_NKUI_NKUIGIZMO_H__

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"

namespace nkentseu {
	namespace nkui {

		// =====================================================================
		//  Types math
		// =====================================================================

		/**
		 * @struct NkUIGizmoVec3
		 * @brief Vecteur 3D minimal du gizmo (x, y, z), sans dépendance à NKMath.
		 */
		struct NkUIGizmoVec3 {
				float32 x = 0.f, y = 0.f, z = 0.f; ///< les trois composantes
		};

		/**
		 * @struct NkUIGizmoTransform
		 * @brief La transformation manipulée par le gizmo : position, rotation en degrés (x, y, z), échelle (1 par
		 *        défaut).
		 */
		struct NkUIGizmoTransform {
				NkUIGizmoVec3 position{0.f, 0.f, 0.f}; ///< position de l'objet
				NkUIGizmoVec3 rotationDeg{0.f, 0.f, 0.f}; ///< rotation, en degrés
				NkUIGizmoVec3 scale{1.f, 1.f, 1.f}; ///< échelle par axe
		};

		// =====================================================================
		//  Enums
		// =====================================================================

		/**
		 * @enum NkUIGizmoMode
		 * @brief Ce que fait le gizmo : déplacer, tourner ou mettre à l'échelle.
		 */
		enum class NkUIGizmoMode : uint8 { NK_UIGizmoMode_Translate = 0, NK_UIGizmoMode_Rotate, NK_UIGizmoMode_Scale };

		/**
		 * @enum NkUIGizmoSpace
		 * @brief Le repère des axes du gizmo : local à l'objet, monde, ou normale.
		 */
		enum class NkUIGizmoSpace : uint8 {
			NK_UIGizmoSpace_Local = 0, ///< repère de l'objet
			NK_UIGizmoSpace_World, ///< repère du monde
			NK_UIGizmoSpace_Normal, ///< repère de la normale
		};

		// Masques d'axes : tous uint8, pas de comparaison >= avec NkStringView possible
		/**
		 * @enum NkUIGizmoAxisMask
		 * @brief Les axes que le gizmo montre et laisse saisir, en drapeaux combinables (X = 1, Y = 2, Z = 4, tous =
		 *        7).
		 */
		enum NkUIGizmoAxisMask : uint8 {
			NK_UIGizmoAxisMask_None = 0, ///< aucun axe
			NK_UIGizmoAxisMask_X = 1, ///< axe X
			NK_UIGizmoAxisMask_Y = 2, ///< axe Y
			NK_UIGizmoAxisMask_Z = 4, ///< axe Z
			NK_UIGizmoAxisMask_All = 7, ///< les trois axes
		};

		// Codes d'axe actif : séparés des masques pour éviter les ambiguïtés
		// (jamais comparés avec >= dans le code de production)
		/** @brief Code de l'axe actif : X seul. */
		static constexpr uint8 NKGIZMO_AX_X = 1u;
		/** @brief Code de l'axe actif : Y seul. */
		static constexpr uint8 NKGIZMO_AX_Y = 2u;
		/** @brief Code de l'axe actif : Z seul. */
		static constexpr uint8 NKGIZMO_AX_Z = 4u;
		/** @brief Code de l'axe actif : le plan XY. */
		static constexpr uint8 NKGIZMO_AX_XY = 3u; // plan XY
		/** @brief Code de l'axe actif : le plan XZ. */
		static constexpr uint8 NKGIZMO_AX_XZ = 5u; // plan XZ
		/** @brief Code de l'axe actif : le plan YZ. */
		static constexpr uint8 NKGIZMO_AX_YZ = 6u; // plan YZ
		/** @brief Code de l'axe actif : toutes les directions (échelle uniforme ou déplacement libre). */
		static constexpr uint8 NKGIZMO_AX_UNI = 255u; // scale uniforme / translate libre

		// =====================================================================
		//  Snap
		// =====================================================================

		/**
		 * @struct NkUIGizmoSnap
		 * @brief L'aimantation : active ou non, pas de translation (unités), de rotation (degrés) et d'échelle.
		 */
		struct NkUIGizmoSnap {
				bool enabled = false; ///< aimantation active
				float32 translateStep = 0.25f; ///< pas de translation
				float32 rotateStepDeg = 15.f; ///< pas de rotation, en degrés
				float32 scaleStep = 0.1f; ///< pas d'échelle
		};

		// =====================================================================
		//  Configuration du gizmo
		//
		//  axisLength : longueur FIXE en pixels, indépendante de la caméra.
		//               Mis ici (dans cfg), PAS dans NkUIGizmo3DDesc.
		// =====================================================================

		/**
		 * @struct NkUIGizmoConfig
		 * @brief Les réglages du gizmo : mode, repère, axes visibles, aimantation, tailles en pixels FIXES
		 *        (indépendantes de la caméra), éléments montrés et couleurs des axes.
		 */
		struct NkUIGizmoConfig {
				NkUIGizmoMode mode = NkUIGizmoMode::NK_UIGizmoMode_Translate; ///< translation, rotation ou échelle
				NkUIGizmoSpace space = NkUIGizmoSpace::NK_UIGizmoSpace_World; ///< repère de manipulation
				uint8 axisMask = NK_UIGizmoAxisMask_All; ///< axes permis (NkUIGizmoAxisMask)
				NkUIGizmoSnap snap{}; ///< réglages de l'aimantation

				// Dimensions (toutes en pixels, fixes)
				float32 axisLength = 90.f; ///< longueur des axes en px (FIXE)
				float32 axisThickness = 2.f; ///< épaisseur des axes, en pixels
				float32 handleRadius = 5.5f; ///< rayon des poignées, en pixels
				float32 planeSize = 0.38f; ///< taille plan = axisLength * planeSize

				/// @brief Visibilité
				bool showCenter = true;
				bool showAxisLabels = true; ///< montre le nom des axes
				bool showGrid = true; ///< montre la grille
				bool showPlanes = true; ///< montre les poignées de plan
				bool showCenterMove = true; ///< montre la poignée centrale de déplacement
				bool showCenterScale = true; ///< montre la poignée centrale d'échelle
				bool showSnapGrid = true; ///< montre la grille d'aimantation
				bool showRotationAngle = true; ///< montre l'angle pendant la rotation
				bool active = true; ///< le gizmo répond à la souris

				/// @brief Couleurs
				NkColor colorX = {220, 80, 80, 235};
				NkColor colorY = {80, 220, 120, 235}; ///< couleur de l'axe Y
				NkColor colorZ = {80, 140, 220, 235}; ///< couleur de l'axe Z
				NkColor colorHL = {245, 245, 245, 255}; ///< couleur de surbrillance

				/// @brief Options modeMask (bits: 0=translate,1=rotate,2=scale)
				/// 0 = utilise mode seul
				uint8 modeMask = 0;
		};

		// =====================================================================
		//  Grille : infinie avec fade-out
		// =====================================================================

		/**
		 * @struct NkUIGridConfig
		 * @brief Les réglages de la grille : axes et plans montrés, taille d'une cellule en pixels, nombre de lignes,
		 *        fondu vers l'horizon, sol plein, couleurs.
		 */
		struct NkUIGridConfig {
				bool enabled = true; ///< la grille est dessinée

				/// @brief Axes
				bool showAxisX = true;
				bool showAxisY = true; ///< montre l'axe Y
				bool showAxisZ = true; ///< montre l'axe Z

				/// @brief Plans
				bool showPlane2D = true;
				bool showPlaneXZ = true; ///< plan principal (sol)
				bool showPlaneXY = false; ///< montre le plan XY
				bool showPlaneYZ = false; ///< montre le plan YZ

				// Apparence grille
				float32 cellSizePx = 24.f; ///< taille d'une cellule en pixels
				int32 lineCount = 40;	   ///< nombre de lignes (0 = infini simulé)
				bool infinite = true;	   ///< fondu vers l'horizon
				float32 fadeStart = 0.55f; ///< début du fade-out (0..1 de la demi-grille)
				bool solid = false;		   ///< plan de sol plein (rempli) ou wireframe

				/// @brief Couleurs
				NkColor lineColor = {62, 70, 85, 130};
				NkColor solidColor = {30, 35, 45, 110}; ///< couleur si solid=true
				NkColor axisXColor = {220, 84, 84, 220}; ///< couleur de l'axe X de la grille
				NkColor axisYColor = {84, 220, 120, 220}; ///< couleur de l'axe Y de la grille
				NkColor axisZColor = {84, 140, 220, 220}; ///< couleur de l'axe Z de la grille
		};

		// =====================================================================
		//  Description de la vue 3D
		//
		//  N'a PAS de axisLength : c'est dans NkUIGizmoConfig.
		//  L'app fournit uniquement les directions d'axes projetées et l'origine.
		// =====================================================================

		/**
		 * @struct NkUIGizmo3DDesc
		 * @brief La vue 3D vue par le gizmo : rectangle du viewport, origine de l'objet à l'écran, directions projetées
		 *        des trois axes (en pixels, normalisées) et unités du monde par pixel. L'application les calcule depuis
		 *        sa caméra.
		 */
		struct NkUIGizmo3DDesc {
				NkRect viewport{}; ///< rectangle du viewport
				NkVec2 originPx{};				///< position écran de l'objet
				NkVec2 axisXDirPx{1.f, 0.f};	///< direction X normalisée (screen-space)
				NkVec2 axisYDirPx{0.f, -1.f};	///< direction Y normalisée (screen-space)
				NkVec2 axisZDirPx{0.7f, 0.5f};	///< direction Z normalisée (screen-space)
				float32 unitsPerPixel = 0.014f; ///< 1px = N unités monde (1/scale)
		};

		/**
		 * @struct NkUIGizmo2DDesc
		 * @brief La vue 2D vue par le gizmo : rectangle du viewport et origine à l'écran, en pixels.
		 */
		struct NkUIGizmo2DDesc {
				NkRect viewport{}; ///< rectangle du viewport
				NkVec2 originPx{}; ///< origine à l'écran, en pixels
		};

		// =====================================================================
		//  État runtime : axes gelés au début du drag
		// =====================================================================

		/**
		 * @struct NkUIGizmoState
		 * @brief L'état d'un gizmo d'une image à l'autre : survol, saisie en cours, axe saisi, axes et origine gelés au
		 *        début du glisser, cumuls du glisser et de l'aimantation. Il appartient à l'appelant, un par gizmo.
		 */
		struct NkUIGizmoState {
				bool hovered = false; ///< la souris survole le gizmo
				bool active = false; ///< une saisie est en cours
				uint8 activeAxis = NK_UIGizmoAxisMask_None; ///< axe saisi (NkUIGizmoAxisMask)

				NkVec2 dragStartPx{}; ///< point de départ du glisser, en pixels
				float32 dragAccum = 0.f; ///< cumul du glisser

				/// @brief Snapshot au début du drag (gelés pendant toute l'interaction)
				NkVec2 frozenAxisX{1.f, 0.f};
				NkVec2 frozenAxisY{0.f, -1.f}; ///< direction de l'axe Y gelée au début du glisser
				NkVec2 frozenAxisZ{0.7f, 0.5f}; ///< direction de l'axe Z gelée au début du glisser
				NkVec2 frozenOrigin{}; ///< origine gelée au début du glisser

				/// @brief Accumulateurs (delta total depuis le début du drag)
				float32 accumX = 0.f, accumY = 0.f, accumZ = 0.f;

				/// @brief Accumulateurs snap par axe
				float32 snapAccumX = 0.f, snapAccumY = 0.f, snapAccumZ = 0.f;
		};

		// =====================================================================
		//  Résultat
		// =====================================================================

		/**
		 * @struct NkUIGizmoResult
		 * @brief Ce que rend une manipulation : changé ou non, survol, saisie, axe actif, variations de l'image et
		 *        cumuls depuis le début du glisser (position, rotation en degrés, échelle).
		 */
		struct NkUIGizmoResult {
				bool changed = false; ///< la transformation a changé pendant cette image
				bool hovered = false; ///< la souris survole le gizmo
				bool active = false; ///< une saisie est en cours
				uint8 activeAxis = NK_UIGizmoAxisMask_None; ///< axe actif (NkUIGizmoAxisMask)

				NkUIGizmoVec3 deltaPosition{}; ///< variation de position de l'image
				NkUIGizmoVec3 deltaRotationDeg{}; ///< variation de rotation de l'image, en degrés
				NkUIGizmoVec3 deltaScale{}; ///< variation d'échelle de l'image

				NkUIGizmoVec3 totalPosition{}; ///< translation cumulée depuis le début du glisser
				NkUIGizmoVec3 totalRotationDeg{}; ///< rotation cumulée depuis le début du glisser, en degrés
				NkUIGizmoVec3 totalScale{}; ///< échelle cumulée depuis le début du glisser
		};

		// =====================================================================
		//  NkUIGizmo
		// =====================================================================

		/**
		 * @struct NkUIGizmo
		 * @brief Gizmos de transformation et grilles, en mode immédiat : fonctions statiques qui dessinent, lisent la
		 *        souris du contexte et modifient la transformation donnée.
		 */
		struct NKUI_API NkUIGizmo {
				/**
				 * @fn DrawGrid2D
				 * @brief Dessine une grille 2D (le plan XY) dans un rectangle de l'écran.
				 * @param cfg Les réglages de la grille.
				 * @param dl La liste de dessin.
				 * @param viewport Le rectangle où dessiner, en pixels.
				 * @param originPx L'origine du plan à l'écran, en pixels.
				 */
				static void DrawGrid2D(const NkUIGridConfig &cfg, NkUIDrawList &dl, NkRect viewport,
									   NkVec2 originPx) noexcept;

				/**
				 * @fn DrawGrid3D
				 * @brief Dessine une grille finie projetée sur le sol de la vue 3D ; avec cfg.infinite, les lignes
				 *        s'effacent vers le bord, ce qui donne l'illusion d'une grille sans fin.
				 * @param cfg Les réglages de la grille.
				 * @param dl La liste de dessin.
				 * @param desc La vue 3D (origine et directions projetées).
				 * @param gizmoCfg Les réglages du gizmo (repère et tailles).
				 */
				static void DrawGrid3D(const NkUIGridConfig &cfg, NkUIDrawList &dl, const NkUIGizmo3DDesc &desc,
									   const NkUIGizmoConfig &gizmoCfg) noexcept;

				/**
				 * @fn Manipulate2D
				 * @brief Gizmo 2D : dessine les axes X et Y à l'origine, et les fait glisser à la souris (bouton
				 *        gauche).
				 * @param ctx Le contexte de l'image (souris, clic consommé à la saisie).
				 * @param dl La liste de dessin.
				 * @param desc La vue 2D.
				 * @param cfg Les réglages du gizmo (mode, axes, aimantation ; la grille par défaut est tracée si
				 *            showGrid).
				 * @param state L'état du gizmo, mis à jour.
				 * @param transform La transformation, MODIFIÉE pendant le glisser (en 2D, la position est un décalage
				 *                  en pixels depuis l'origine).
				 * @return Le résultat de l'image : survol, saisie, axe et variations.
				 */
				static NkUIGizmoResult Manipulate2D(NkUIContext &ctx, NkUIDrawList &dl, const NkUIGizmo2DDesc &desc,
													const NkUIGizmoConfig &cfg, NkUIGizmoState &state,
													NkUIGizmoTransform &transform) noexcept;

				/**
				 * @fn Manipulate3D
				 * @brief Gizmo 3D : dessine les poignées selon cfg.mode et les fait glisser à la souris ; les axes sont
				 *        gelés au début du glisser.
				 * @param ctx Le contexte de l'image (souris, clic consommé à la saisie).
				 * @param dl La liste de dessin.
				 * @param desc La vue 3D (origine, directions projetées, unités par pixel).
				 * @param cfg Les réglages du gizmo.
				 * @param state L'état du gizmo, mis à jour.
				 * @param transform La transformation, MODIFIÉE pendant le glisser (position, rotation en degrés ou
				 *                  échelle).
				 * @return Le résultat de l'image : survol, saisie, axe, variations de l'image et cumuls.
				 */
				static NkUIGizmoResult Manipulate3D(NkUIContext &ctx, NkUIDrawList &dl, const NkUIGizmo3DDesc &desc,
													const NkUIGizmoConfig &cfg, NkUIGizmoState &state,
													NkUIGizmoTransform &transform) noexcept;
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIGIZMO_H__
