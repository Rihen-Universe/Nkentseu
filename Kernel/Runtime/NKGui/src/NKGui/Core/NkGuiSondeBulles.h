// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUISONDEBULLES_H__
#define __NKENTSEU_NKGUI_NKGUISONDEBULLES_H__
// -----------------------------------------------------------------------------
// @File    NkGuiSondeBulles.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiSondeBulles.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La sonde des bulles : compter les éléments qui réagissent au survol, et ceux qui n'ont pas d'infobulle.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-introspection.md
 * @ingroup NKGui
 */

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"

namespace nkentseu {
	namespace nkgui {

		struct NkGuiContext;

		/**
		 * @fn NkGuiBubbleProbeState
		 * @brief État de la sonde des bulles, lu dans les variables d'environnement au premier appel.
		 * @return 0 éteinte ; 1 en cours ; 2 relevé écrit (les boîtes sont dessinées).
		 * @ingroup NKGuiCore
		 * @note Le mode « dessiner un relevé » (NK_SONDE_BULLES_DESSINER) rend 2 dès le départ : il n'a rien à sonder.
		 */
		NKENTSEU_NKGUI_API int32 NkGuiBubbleProbeState() noexcept;

		// Les quatre points d'appel, tenus par NkGuiContext (BeginFrame, EndFrame).

		/**
		 * @fn NkGuiBubbleProbeFrameStart
		 * @brief Point d'appel du début d'image : aucun bouton enfoncé, et un pas de temps qui mûrit les bulles.
		 * @param ctx Le contexte NKGui ; ses trois boutons de souris sont relâchés (la sonde ne clique jamais).
		 * @param dt Le pas de temps de l'image, en secondes ; forcé à 0,5 pendant la sonde.
		 * @note Appelé par NkGuiContext::BeginFrame ; sans effet quand la sonde est éteinte.
		 */
		void NkGuiBubbleProbeFrameStart(NkGuiContext &ctx, float32 &dt) noexcept;

		/**
		 * @fn NkGuiBubbleProbeMouse
		 * @brief Point d'appel de la souris : pose le pointeur virtuel sur le point sondé, ou hors de la fenêtre.
		 * @param ctx Le contexte NKGui ; son `input.mousePos` est écrit (jamais la vraie souris).
		 * @note Appelé par NkGuiContext::BeginFrame ; sans effet quand la sonde est éteinte.
		 */
		void NkGuiBubbleProbeMouse(NkGuiContext &ctx) noexcept;

		/**
		 * @fn NkGuiBubbleProbeBeforeEnd
		 * @brief Point d'appel avant la fin d'image : lit la bulle posée puis la retire, sans la peindre.
		 * @param ctx Le contexte NKGui ; `tooltipPose` repasse à faux pendant la sonde.
		 * @note À la fin du relevé, dessine aussi les boîtes (rouge sans bulle, vert avec).
		 */
		void NkGuiBubbleProbeBeforeEnd(NkGuiContext &ctx) noexcept;

		/**
		 * @fn NkGuiBubbleProbeAfterEnd
		 * @brief Point d'appel après la fin d'image : compare la liste de dessin et avance la sonde d'un pas.
		 * @param ctx Le contexte NKGui, lu (taille de la vue, liste de dessin finale).
		 * @note Appelé par NkGuiContext::EndFrame ; sans effet quand la sonde est éteinte.
		 */
		void NkGuiBubbleProbeAfterEnd(NkGuiContext &ctx) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUISONDEBULLES_H__
