// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSSRDECISION_H__
#define __NKENTSEU_NKRENDERER_NKSSRDECISION_H__
/**
 * @file NkSsrDecision.h
 * @brief La décision d'activer les reflets en espace écran, en un seul endroit et sans effet de bord, pour
 *        qu'un banc l'éprouve.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkSsrDecision.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (02/12/2026) LA DECISION DES REFLETS DANS L'ECRAN, a un seul endroit et sans effet de bord
// (ni device ni environnement lus ici), pour qu'un banc l'eprouve hors de l'application :
// Tests\temps_reel_realiste\outils\banc_ssr_decision.cpp (la table de verite, et sa contre-epreuve).
// Appelee par NkRendererImpl::Init, qui lit NK_SSR et passe NkSsrDorsalPossible (NkRender3D.h).
// -----------------------------------------------------------------------------

#include "NKPlatform/NkCGXDetect.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Les dorsaux ou la configuration seule (postProcess.ssr) allume les reflets dans l'ecran.
		 * @param api Le dorsal du device.
		 * @return Vrai pour Vulkan et DX11 ; faux ailleurs (OpenGL et DX12 : a la demande, NK_SSR=1).
		 * @note (02/12/2026) DX11 ajoute par l'arbitrage du coordinateur (delegation de Rodolf) : son reflet s'ecarte
		 * de celui de Vulkan de 1 % du signal (critere_ssr19). OpenGL y entrera quand son ecart passera sous 2 % (7 %
		 * aujourd'hui), DX12 quand il sera mesure. Avant : Vulkan seul.
		 */
		inline bool NkSsrDefaults(::nkentseu::graphics::NkGraphicsApi api) noexcept {
			return api == ::nkentseu::graphics::NkGraphicsApi::NK_GraphicsApi_Vulkan ||
				   api == ::nkentseu::graphics::NkGraphicsApi::NK_GraphicsApi_DX11;
		}

		/**
		 * @brief Decide si les reflets dans l'ecran sont actifs.
		 * @param api Le dorsal du device.
		 * @param variable Le texte de NK_SSR (nullptr si absente) : « 1 » les demande, « 0 » les coupe, autre : sans
		 * effet.
		 * @param dorsalPossible NkSsrDorsalPossible(api) : les liaisons 32 a 35 existent sur ce dorsal.
		 * @param deferred Le rendu differe (il n'a pas la variante des reflets).
		 * @param configSsr postProcess.ssr de la configuration, MIS A JOUR par la variable (comme avant : « 1 » ->
		 * vrai, « 0 » -> faux), pour que le journal et la suite lisent la demande effective.
		 * @return Vrai si les reflets sont actifs : demandes (configuration ou variable), sur un dorsal par defaut
		 *         (NkSsrDefaults) ou, ailleurs, demandes EXPLICITEMENT par NK_SSR=1 sur un dorsal possible ; jamais en
		 *         rendu differe.
		 * @note Sans etat : appelable a chaque Init (un rechargement repasse ici et obtient la meme reponse).
		 */
		inline bool NkSsrDecide(::nkentseu::graphics::NkGraphicsApi api, const char *variable, bool dorsalPossible,
								bool deferred, bool &configSsr) noexcept {
			const bool explicitRequest = variable && variable[0] == '1';
			if (explicitRequest)
				configSsr = true;
			else if (variable && variable[0] == '0')
				configSsr = false;
			const bool dorsalOk = NkSsrDefaults(api) || (explicitRequest && dorsalPossible);
			return configSsr && dorsalOk && !deferred;
		}

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSSRDECISION_H__
