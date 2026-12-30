// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKBRUMEHORIZON_H__
#define __NKENTSEU_NKRENDERER_NKBRUMEHORIZON_H__
/**
 * @file NkBrumeHorizon.h
 * @brief La brume couleur de l'horizon du ciel, par un seul chemin pour Noge et NKCraft, sur le brouillard de
 *        NkSceneContext.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Environment/NkBrumeHorizon.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (01/12/2026) LA BRUME « COULEUR DE L'HORIZON DU CIEL », UN SEUL CHEMIN POUR NOGE ET NKCRAFT.
//
// Le brouillard est DÉJÀ un seul chemin dans NKRenderer : NkSceneContext (fogEnabled, fogColor, fogDensity, fogStart,
// fogEnd, nappe au sol fogHeightBase / fogThickness / fogWind), lu par le nuanceur PBR (loi exponentielle au carré si
// fogDensity > 0, sinon linéaire début / fin). NKCraft le remplit depuis son panneau (couleur choisie, loi linéaire ou
// exponentielle) ; Noge depuis NkRenduNoge (loi exponentielle, couleur de l'horizon). Ce qui différait : la COULEUR.
// Noge la calculait chez lui ; elle vit ici, pour que NKCraft la propose comme une loi de plus (« Exponentiel, couleur
// de l'horizon du ciel ») sans recopier le calcul.
//
// La couleur : la radiance moyenne du ciel Hosek-Wilkie à 3 degrés au-dessus de l'horizon, sur 16 azimuts, avec la
// même cuisson et la même échelle que le ciel affiché (NkHosekCielPreparer / NkHosekCielEval). Le lointain prend ainsi
// la couleur du ciel qui le borde, au lieu de s'y découper. Elle suit le modèle Hosek même quand le ciel affiché en
// est un autre (gradient, HDRI) : c'est alors l'horizon d'un ciel clair pour le même soleil.
// -----------------------------------------------------------------------------

#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {
		struct NkSkyParams;

		/**
		 * @brief La couleur de l'horizon du ciel, pour la brume.
		 * @param ciel Les paramètres du ciel (le soleil, le trouble de l'air), lus par le modèle Hosek.
		 * @return La radiance linéaire de l'horizon, à la même échelle que le ciel affiché.
		 */
		math::NkVec3f NkFogHorizonColor(const NkSkyParams &ciel);
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKBRUMEHORIZON_H__
