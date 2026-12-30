// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKRenderer/Tools/Animation/NkPoseDebugDraw.h
// -----------------------------------------------------------------------------
// VISUALISATION DEBUG de la physique d'animation M3 (NkAnima). Dessine, via les
// primitives debug de NkRender3D, l'état d'équilibre d'une pose :
//   • le CENTRE DE MASSE (COM, M3.1) — sphère VERT (équilibré) / ROUGE (déséquilibré)
//     / BLANC (INDÉTERMINÉ : aucun appui fourni, l'évaluation n'a pas eu lieu —
//     « pas d'appui » n'est pas « équilibré »),
//   • le POLYGONE DE SUPPORT (M3.2/M3.3) — arêtes + coins,
//   • la PROJECTION du COM sur le sol (fil d'aplomb + cercle),
//   • (option) la direction de bascule.
// Réutilisable : éditeur NkAnima, démos, debug jeu (Noge). Le module de calcul
// (NkPoseMass/NkBalance) reste pur ; SEUL ce helper touche au rendu.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPOSEDEBUGDRAW_H__
#define __NKENTSEU_NKRENDERER_NKPOSEDEBUGDRAW_H__
/**
 * @file NkPoseDebugDraw.h
 * @brief Le dessin de débogage de l'équilibre d'une pose (centre de masse et appuis), par les primitives de NkRender3D.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKAnima/Physics/NkPoseMass.h"

namespace nkentseu {
	namespace renderer {

		class NkRender3D; // fwd

		// Options d'affichage du debug M3.
		/**
		 * @brief Ce que le dessin de débogage de l'équilibre affiche : centre de masse, polygone d'appui,
		 *        aplomb, flèche de bascule, et leurs tailles.
		 */
		struct NkPoseDebugVizOptions {
				bool drawCOM = true;		   // sphère au centre de masse
				bool drawSupport = true;	   // arêtes + coins du polygone de support
				bool drawProjection = true;	   // fil d'aplomb COM→sol + cercle au sol
				bool drawTipArrow = false;	   // flèche de direction de bascule (si comVelocity fourni)
				float32 comRadius = 0.05f;	   // rayon de la sphère COM (mètres)
				float32 supportRadius = 0.02f; // rayon des sphères de coin
		};

		/**
		 * @brief Le dessin de débogage de l'équilibre d'une pose (centre de masse et appuis), par NkRender3D.
		 */
		struct NkPoseDebugDraw {
			public:
				// Dessine le debug M3 pour une pose. `jointWorld` = positions monde des joints (count),
				// `mass` = modèle de masse associé, `supportPts` = coins d'appui au sol (supportCount).
				// `comVelocity` (option, pour la flèche de bascule) = vitesse monde du COM.
				/**
				 * @brief Dessine l'équilibre d'une pose.
				 * @param r3d Le rendu 3D qui reçoit les tracés.
				 * @param jointWorld Les positions monde des articulations.
				 * @param count Le nombre d'articulations.
				 * @param mass Le modèle de masse associé à la pose.
				 * @param supportPts Les coins d'appui au sol.
				 * @param supportCount Le nombre de coins d'appui.
				 * @param groundNormal La normale du sol.
				 * @param opt Ce qu'il faut afficher.
				 * @param comVelocity La vitesse monde du centre de masse, pour la flèche de bascule.
				 */
				static void Draw(NkRender3D &r3d, const math::NkVec3f *jointWorld, int32 count,
								 const anim::NkPoseMass &mass, const math::NkVec3f *supportPts, int32 supportCount,
								 const math::NkVec3f &groundNormal = math::NkVec3f{0.f, 1.f, 0.f},
								 const NkPoseDebugVizOptions &opt = NkPoseDebugVizOptions{},
								 const math::NkVec3f &comVelocity = math::NkVec3f{0.f, 0.f, 0.f});
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPOSEDEBUGDRAW_H__
