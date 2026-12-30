/**
 * @file NkCarPaint.h
 * @brief La peinture de carrosserie définie une seule fois : base PBR, vernis et paillettes, lus par trois rendus.
 * @details Le type NK_MaterialType_Car_Paint (gabarit mTmplCarPaint de NkMaterialSystem, « Carrosserie » dans le modeleur)
 *          est la definition : une base PBR (couleur, metal, rugosite), un VERNIS (clearcoat, clearcoatRough)
 *          et des PAILLETTES portees par les deux curseurs que ce type reaffectait deja :
 *            - sheen      = la QUANTITE de paillettes (0 aucune ; leur normale s'incline de
 *                           kNkCpTilt x quantite par axe, cube [-1, 1]^3) ;
 *            - anisotropy = leur DENSITE, 0 a 1 (cote d'une paillette : 1 / (40 x 50^densite) m, de 25 a 0,5 mm).
 *          Le vernis : une couche dielectrique (n = 1,5, F0 = 0,04) de normale LISSE (la « Coat Normal » de
 *          Cycles) ; la base, de normale inclinee par la paillette de sa cellule, est attenuee de l'albedo du
 *          vernis vu (1 - poids x albedo), comme le Principled de Cycles.
 *
 *          Les lecteurs : le temps reel (CarPaint/NkSL/carpaint.frag.nksl = pbr.frag.nksl avec
 *          NK_PEINTURE_CARROSSERIE), le traceur de chemins (NkPathTracerCore.cpp et traceur_chemins.comp.nksl :
 *          meme hachage des cellules, meme inclinaison) et la reference Cycles des bancs
 *          (Tests/rendu_realiste/outils/reference_cycles2.py). Qui change une formule ici change les trois.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKCARPAINT_H__
#define __NKENTSEU_NKRENDERER_NKCARPAINT_H__

#include "NKCore/NkTypes.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		/// @brief inclinaison des paillettes par unite de quantite (par axe)
		constexpr float32 kNkCpTilt = 0.6f;
		/// @brief paillettes par metre a densite 0, et le rapport de densite 0 -> 1
		constexpr float32 kNkCpDensityMin = 40.f;
		constexpr float32 kNkCpDensityRatio = 50.f; ///< Rapport des densités employé par la peinture de carrosserie.

		/**
		 * @brief Le côté d'une paillette pour une densité donnée.
		 * @param density La densité (le champ anisotropy du matériau), bornée à [0, 1].
		 * @return Le côté de la paillette, en mètres.
		 */
		inline float32 NkCpFlakeSize(float32 density) {
			const float32 d = density < 0.f ? 0.f : (density > 1.f ? 1.f : density);
			return 1.f / (kNkCpDensityMin * (float32)math::NkPow((float64)kNkCpDensityRatio, (float64)d));
		}

		/**
		 * @brief L'inverse de NkCpFlakeSize : la densité qui donne un côté de paillette.
		 * @param sizeM Le côté de la paillette, en mètres ; hors de [0,5 mm ; 25 mm], la densité est bornée.
		 * @return La densité, dans [0, 1].
		 */
		inline float32 NkCpDensityFromSize(float32 sizeM) {
			if (sizeM <= 0.f)
				return 1.f;
			const float64 d = math::NkLog(1.0 / ((float64)kNkCpDensityMin * (float64)sizeM)) /
							  math::NkLog((float64)kNkCpDensityRatio);
			return d < 0.0 ? 0.f : (d > 1.0 ? 1.f : (float32)d);
		}

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKCARPAINT_H__
