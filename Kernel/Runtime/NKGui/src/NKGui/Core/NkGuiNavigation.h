// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

/**
 * @file NkGuiNavigation.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La navigation au focus : passer d'un contrôle à l'autre à la manette, à la télécommande ou aux flèches, et
 * l'activer.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-navigation.md
 * @ingroup NKGui
 */

#ifndef __NKENTSEU_NKGUI_NKGUINAVIGATION_H__
#define __NKENTSEU_NKGUI_NKGUINAVIGATION_H__

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"

namespace nkentseu {
	namespace nkgui {

		struct NkGuiContext;

		/**
		 * @enum NkGuiNavDirection
		 * @brief Direction demandée à la navigation au focus pour une image.
		 * @ingroup NKGuiCore
		 * @note `Aucune` : le focus reste où il est.
		 */
		enum class NkGuiNavDirection : uint8 {
			NK_GuiNavDirection_None = 0,
			NK_GuiNavDirection_Up,
			NK_GuiNavDirection_Down,
			NK_GuiNavDirection_Left,
			NK_GuiNavDirection_Right
		};

		/**
		 * @struct NkGuiNavigation
		 * @brief État de la navigation au focus (manette, flèches, télécommande), tenu par l'application.
		 * @ingroup NKGuiCore
		 * @note Éteinte par défaut (`actif` faux) : aucune application ne change de conduite sans l'allumer.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiNavigation {
				/** @brief Navigation allumée. ⚠️ Faux par défaut : rien ne se passe tant qu'on ne l'allume pas. */
				bool active = false;
				/** @brief Le contrôle focalisé (id de sa note dans l'introspection) ; NKGUI_ID_NONE = aucun encore. */
				NkGuiId focus = NKGUI_ID_NONE;
				/** @brief Rectangle du contrôle focalisé, relevé à l'image d'avant, en pixels de la vue. */
				NkRect focusRect = {0.f, 0.f, 0.f, 0.f};
				/** @brief Le pointeur virtuel est posé ; repasse à faux dès que la souris bouge. */
				bool pilote = false;
				/** @brief Activation en cours : 0 rien, 1 viser, 2 appuyer, 3 relâcher (une étape par image). */
				int32 phase = 0;
				/** @brief Annulation en cours : Échap posé une image, relâché la suivante. */
				bool escapeSet = false;
		};

		/**
		 * @fn NkGuiNavAdvance
		 * @brief Avance la navigation d'une image : déplace le focus, puis active ou annule.
		 * @param ctx Le contexte NKGui ; la navigation agit par son `input` (pointeur virtuel, clic, Échap).
		 * @param nav L'état de navigation de l'application, mis à jour.
		 * @param direction La direction demandée (croix, stick ou flèches, avec la répétition voulue par
		 * l'application).
		 * @param enable Vrai pour activer le contrôle focalisé (bouton Sud) : un clic complet sur trois images.
		 * @param cancel Vrai pour annuler (bouton Est) : un Échap posé puis relâché.
		 * @note À appeler une fois par image, AVANT `BeginFrame` et après les événements. Sans effet si `nav.actif` est
		 *       faux.
		 */
		NKENTSEU_NKGUI_API void NkGuiNavAdvance(NkGuiContext &ctx, NkGuiNavigation &nav, NkGuiNavDirection direction,
												bool enable, bool cancel) noexcept;

		/**
		 * @fn NkGuiNavDraw
		 * @brief Dessine le cadre du focus dans la surimpression.
		 * @param ctx Le contexte NKGui, entre `BeginFrame` et `EndFrame`.
		 * @param nav L'état de navigation, lu seulement.
		 * @note Sans effet si la navigation est éteinte, non pilotée ou sans focus.
		 */
		NKENTSEU_NKGUI_API void NkGuiNavDraw(NkGuiContext &ctx, const NkGuiNavigation &nav) noexcept;

		/**
		 * @fn NkGuiNavMouseMoved
		 * @brief Rend la main à la souris : le pointeur virtuel s'efface et une activation en cours s'arrête.
		 * @param nav L'état de navigation, mis à jour (`pilote` faux, `phase` à 0 ; le focus est gardé).
		 * @note À appeler quand la vraie souris a bougé.
		 */
		NKENTSEU_NKGUI_API void NkGuiNavMouseMoved(NkGuiNavigation &nav) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUINAVIGATION_H__
